#include <print>
#include <query/query.hpp>
#include <string>
#include <string_view>

static std::string_view operatorText(TokenType type) {
  switch (type) {
  case TokenType::Equal:
    return "=";
  case TokenType::NotEqual:
    return "!=";
  case TokenType::Less:
    return "<";
  case TokenType::LessEqual:
    return "<=";
  case TokenType::Greater:
    return ">";
  case TokenType::GreaterEqual:
    return ">=";
  default:
    return "?";
  }
}

static std::string columnText(const std::string &name) {
  return name.contains(' ') ? "[" + name + "]" : name;
}

static std::string valueText(const Value &value) {
  switch (value.kind) {
  case Value::Kind::Column:
    return columnText(value.text);
  case Value::Kind::String:
    return "'" + value.text + "'";
  case Value::Kind::Number:
    return value.text;
  }
  return value.text;
}

static std::string expressionText(const Expression &e) {
  switch (e.kind) {
  case Expression::Kind::Comparison:
    return valueText(e.left) + " " + std::string(operatorText(e.operator_)) +
           " " + valueText(e.right);
  case Expression::Kind::IsNull:
    return valueText(e.left) + " IS NULL";
  case Expression::Kind::IsNotNull:
    return valueText(e.left) + " IS NOT NULL";
  case Expression::Kind::And:
    return "(" + expressionText(*e.left_side) + " AND " +
           expressionText(*e.right_side) + ")";
  case Expression::Kind::Or:
    return "(" + expressionText(*e.left_side) + " OR " +
           expressionText(*e.right_side) + ")";
  case Expression::Kind::Not:
    return "NOT " + expressionText(*e.left_side);
  }
  return "?";
}

void Query::print() const {
  std::print("select:   ");
  if (selectAll)
    std::print("*");
  for (size_t i = 0; i < columns.size(); i++)
    std::print("{}{}", i > 0 ? ", " : "", columnText(columns[i]));
  std::print("\n");

  if (where)
    std::print("where:    {}\n", expressionText(*where));

  if (!order_by.empty()) {
    std::print("order by: ");
    for (size_t i = 0; i < order_by.size(); i++)
      std::print("{}{} {}", i > 0 ? ", " : "", columnText(order_by[i].column),
                 order_by[i].ascending ? "ASC" : "DESC");
    std::print("\n");
  }

  if (limit)
    std::print("limit:    {}\n", *limit);
}

void Expression::print() const { std::print("{}", expressionText(*this)); }
