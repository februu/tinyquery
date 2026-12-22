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

    size_t line = 1;

    const auto end_field = [&] {
        record.fields.push_back(std::move(field));
        field = Field{};
    };

    const auto end_record = [&] {
        if (!record.fields.empty() || !trim(field.text).empty()) {
            end_field();
            record.line = line;
            records.push_back(std::move(record));
        }
        record = Record{};
        field = Field{};
    };

    for (size_t i = 0; i < text.size(); ++i) {
        const char c = text[i];
        if (c == delimiter) {
            end_field();
        } else if (c == '\n' || c == '\r') {
            if (c == '\r' && i + 1 < text.size() && text[i + 1] == '\n')
                ++i;
            end_record();
            ++line;
        } else {
            field.text += c;
        }
    }
    end_record();
    return records;
}

} //namespace