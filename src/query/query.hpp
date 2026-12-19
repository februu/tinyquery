#pragma once
#include <optional>
#include <string>
#include <vector>

struct Query {
  bool selectAll = false;           // true for SELECT *
  std::vector<std::string> columns; // columns to return
  std::optional<size_t> limit;      // empty = no LIMIT
};