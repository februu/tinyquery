#pragma once
#include <cstddef>
#include <expected>
#include <optional>
#include <string>
#include <string_view>
#include <variant>
#include <vector>

enum class ColumnType { Null, Number, String };

enum class Header { Auto, Present, Absent };

using Cell = std::variant<std::monostate, double, std::string>;

struct Table {
  std::vector<std::string> columns;
  std::vector<ColumnType> types;
  std::vector<std::vector<Cell>> rows;

  std::optional<size_t> column_index(std::string_view name) const;
};

const char *to_string(ColumnType type);

std::expected<Table, std::string> parse_csv(std::string_view text, char delimiter = ',', Header header = Header::Auto);

std::expected<Table, std::string> load_csv(const std::string &path, char delimiter = ',', Header header = Header::Auto);

std::expected<void, std::string> save_csv(const Table &table, const std::string &path, char delimiter = ',');
