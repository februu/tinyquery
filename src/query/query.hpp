#pragma once
#include <memory.h>
#include <optional>
#include <query/token.hpp>
#include <string>
#include <vector>

struct Value {
  enum class Kind { Column, Number, String };
  Kind kind;
  std::string text;
};

struct Expression {
  enum class Kind { Comparison, And, Or, Not };
  Kind kind;

  // used when kind == Comparison
  Value left;
  TokenType op;
  Value right;

  // used when kind == And / Or / Not
  std::unique_ptr<Expression> lhs;
  std::unique_ptr<Expression> rhs;
};

struct OrderBy {
  std::string column;
  bool ascending = true;
};

struct Query {
  bool selectAll = false;            // true for SELECT *
  std::vector<std::string> columns;  // columns to return
  std::optional<size_t> limit;       // empty = no LIMIT
  std::vector<OrderBy> order_by;     // columns and asc/desc
  std::unique_ptr<Expression> where; // AST, empty = no WHERE
};