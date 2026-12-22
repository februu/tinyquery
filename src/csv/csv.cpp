#include <csv/csv.hpp>

#include <charconv>
#include <cmath>
#include <format>
#include <fstream>
#include <sstream>
#include <system_error>
#include <unordered_set>
#include <utility>

namespace {

constexpr std::string_view whitespace = " \t";

struct Field {
    std::string text;
    bool quoted = false;
};

struct Record {
    std::vector<Field> fields;
    size_t line = 1;
};

enum class ParseState {
    Unquoted,
    Quoted,
    AfterQuote
};

std::string_view trim(std::string_view s) {
    const auto begin = s.find_first_not_of(whitespace);

    if (begin == std::string_view::npos)
        return {};

    const auto end = s.find_last_not_of(whitespace);

    return s.substr(begin, end - begin + 1);
}

std::expected<std::vector<Record>, std::string>
split_records(std::string_view text, char delimiter) {
    std::vector<Record> records;

    Record record;
    Field field;

    ParseState state = ParseState::Unquoted;

    size_t line = 1;
    size_t record_start_line = 1;
    size_t quote_start_line = 1;

    const auto end_field = [&] {
        record.fields.push_back(std::move(field));
        field = Field{};
        state = ParseState::Unquoted;
    };

    const auto end_record = [&] {
        if (!record.fields.empty() ||
            field.quoted ||
            !trim(field.text).empty()) {

            end_field();
            record.line = record_start_line;
            records.push_back(std::move(record));
        }

        record = Record{};
        field = Field{};
        state = ParseState::Unquoted;
    };

    for (size_t i = 0; i < text.size(); ++i) {
        const char c = text[i];

        // Reading a quoted field
        if (state == ParseState::Quoted) {
            if (c == '"') {
                if (i + 1 < text.size() && text[i + 1] == '"') {
                    field.text += '"';
                    ++i;
                } else {
                    state = ParseState::AfterQuote;
                }
            } else {
                field.text += c;

                if (c == '\n' ||
                    (c == '\r' &&
                     (i + 1 == text.size() || text[i + 1] != '\n')))
                    ++line;
            }

            continue;
        }

        // End of a field
        if (c == delimiter) {
            end_field();
            continue;
        }

        // End of a record
        if (c == '\n' || c == '\r') {
            if (c == '\r' && i + 1 < text.size()
                && text[i + 1] == '\n')
                ++i;

            end_record();

            ++line;
            record_start_line = line;

            continue;
        }

        // Characters after a closing quote
        if (state == ParseState::AfterQuote) {
            if (c == ' ' || c == '\t')
                continue;

            return std::unexpected(
                std::format(
                    "line {}: unexpected character after closing quote",
                    line
                )
            );
        }

        // Beginning of a quoted field
        if (c == '"') {
            if (!trim(field.text).empty())
                return std::unexpected(
                    std::format("line {}: unexpected quote", line)
                );

            field.text.clear();
            field.quoted = true;
            quote_start_line = line;
            state = ParseState::Quoted;

            continue;
        }

        // Regular character
        field.text += c;
    }

    if (state == ParseState::Quoted)
        return std::unexpected(
            std::format(
                "line {}: unterminated quoted field",
                quote_start_line
            )
        );

    end_record();

    return records;
}

std::string_view field_value(const Field &field) {
    return field.quoted
        ? std::string_view{field.text}
        : trim(field.text);
}

std::optional<double> parse_number(std::string_view s) {
    if (s.empty())
        return std::nullopt;

    if (s.front() == '+') {
        s.remove_prefix(1);

        if (s.empty() || s.front() == '-' || s.front() == '+')
            return std::nullopt;
    }

    double value{};
    const auto end = s.data() + s.size();

    const auto [ptr, ec] =
        std::from_chars(s.data(), end, value);

    if (ec != std::errc{} || ptr != end || !std::isfinite(value))
        return std::nullopt;

    return value;
}

bool looks_like_header(const Record &record) {
    for (const auto &field : record.fields) {
        if (parse_number(field_value(field)))
            return false;
    }

    return true;
}

} //namespace

std::optional<size_t>
Table::column_index(std::string_view name) const {
    for (size_t i = 0; i < columns.size(); ++i) {
        if (columns[i] == name)
            return i;
    }
    return std::nullopt;
}

const char *to_string(ColumnType type) {
    switch (type) {
    case ColumnType::Null:
        return "null";

    case ColumnType::Number:
        return "number";

    case ColumnType::String:
        return "string";
    }
    return "?";
}

std::expected<Table, std::string>
parse_csv(std::string_view text, char delimiter, Header header) {
    if (delimiter == '"' || delimiter == '\n' ||
        delimiter == '\r' || delimiter == '\0')
        return std::unexpected("invalid delimiter");

    // Remove UTF-8 BOM
    if (text.starts_with("\xEF\xBB\xBF"))
        text.remove_prefix(3);

    auto records = split_records(text, delimiter);

    if (!records)
        return std::unexpected(records.error());

    if (records->empty())
        return std::unexpected("file is empty");

    Table table;

    const auto &first_record = records->front();
    const size_t column_count = first_record.fields.size();

    const bool has_header =
        header == Header::Present ||
        (header == Header::Auto &&
         looks_like_header(first_record));

    // Detect or generate column names
    std::unordered_set<std::string> seen;

    for (size_t c = 0; c < column_count; ++c) {
        std::string name;

        if (has_header)
            name = field_value(first_record.fields[c]);

        if (name.empty())
            name = std::format("col{}", c + 1);

        if (!seen.insert(name).second)
            return std::unexpected(
                std::format(
                    "line {}: duplicate column name '{}'",
                    first_record.line, name
                )
            );
        table.columns.push_back(std::move(name));
    }

    const size_t first_data_row = has_header ? 1 : 0;

    // Detect column types
    table.types.resize(column_count, ColumnType::Null);

    for (size_t r = first_data_row; r < records->size(); ++r) {
        const auto &record = (*records)[r];

        if (record.fields.size() != column_count)
            return std::unexpected(
                std::format(
                    "line {}: expected {} fields, got {}",
                    record.line,
                    column_count,
                    record.fields.size()
                )
            );

        for (size_t c = 0; c < column_count; ++c) {
            const auto value = field_value(record.fields[c]);
            auto &type = table.types[c];

            if (value.empty() || type == ColumnType::String)
                continue;

            if (parse_number(value))
                type = ColumnType::Number;
            else
                type = ColumnType::String;
        }
    }

    // Convert fields into typed cells
    table.rows.reserve(records->size() - first_data_row);

    for (size_t r = first_data_row; r < records->size(); ++r) {
        const auto &record = (*records)[r];

        std::vector<Cell> row;
        row.reserve(column_count);

        for (size_t c = 0; c < column_count; ++c) {
            const auto value = field_value(record.fields[c]);

            if (value.empty())
                row.emplace_back(std::monostate{});

            else if (table.types[c] == ColumnType::Number)
                row.emplace_back(*parse_number(value));

            else
                row.emplace_back(std::string{value});
        }

        table.rows.push_back(std::move(row));
    }
    return table;
}

std::expected<Table, std::string>
load_csv(const std::string &path, char delimiter, Header header) {
    std::ifstream file(path, std::ios::binary);

    if (!file)
        return std::unexpected(
            std::format("cannot open file '{}'", path)
        );

    std::ostringstream buffer;
    buffer << file.rdbuf();

    if (file.bad() || buffer.bad())
        return std::unexpected(
            std::format("error while reading file '{}'", path)
        );

    auto table = parse_csv(buffer.str(), delimiter, header);

    if (!table)
        return std::unexpected(
            std::format("{}: {}", path, table.error())
        );
    return table;
}

std::expected<void, std::string>
save_csv(const Table &table, const std::string &path, char delimiter) {

    if (delimiter == '"' || delimiter == '\n' ||
        delimiter == '\r' || delimiter == '\0')
        return std::unexpected("invalid delimiter");

    // Validate table before opening the output file
    for (const auto &row : table.rows) {
        if (row.size() != table.columns.size())
            return std::unexpected("invalid row size");
    }

    std::ofstream file(path, std::ios::binary);

    if (!file)
        return std::unexpected(
            std::format("cannot open file '{}'", path)
        );

    // Write a single CSV field
    const auto write_field = [&](std::string_view value) {
        const bool needs_quotes =
            value.empty() ||
            value.find(delimiter) != std::string_view::npos ||
            value.find_first_of("\"\r\n") != std::string_view::npos ||
            value != trim(value);

        if (!needs_quotes) {
            file << value;
            return;
        }

        file << '"';

        for (char c : value) {
            if (c == '"')
                file << '"';

            file << c;
        }

        file << '"';
    };

    // Write column names
    for (size_t c = 0; c < table.columns.size(); ++c) {
        if (c != 0)
            file << delimiter;

        write_field(table.columns[c]);
    }

    file << '\n';

    // Write rows
    for (const auto &row : table.rows) {
        for (size_t c = 0; c < row.size(); ++c) {
            if (c != 0)
                file << delimiter;

            const Cell &cell = row[c];

            if (const auto *number = std::get_if<double>(&cell))
                file << std::format("{}", *number);

            else if (const auto *text = std::get_if<std::string>(&cell))
                write_field(*text);

            else if (row.size() == 1)
                file << "\"\"";
        }

        file << '\n';
    }

    file.close();

    if (!file)
        return std::unexpected(
            std::format("error while writing file '{}'", path)
        );
    return {};
}