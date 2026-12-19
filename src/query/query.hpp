#pragma once
#include <optional>
#include <string>
#include <vector>

struct OrderBy {
  std::string column;
  bool ascending = true;
};
struct Query {
  bool selectAll = false;           // true for SELECT *
  std::vector<std::string> columns; // columns to return
  std::optional<size_t> limit;      // empty = no LIMIT
  std::vector<OrderBy> order_by;    // columns and asc/desc
};