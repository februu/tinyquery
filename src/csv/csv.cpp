#include <csv/csv.hpp>
#include <format>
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

} //namespace