#include <print>
#include <query/query.hpp>

void Query::print() const {
  std::print("Select all? {}\n", selectAll);
  std::print("columns? {}\n", columns);
  if (limit.has_value())
    std::print("{}\n", limit.value());
  for (const auto &o : order_by)
    std::print("order by {} {}\n", o.column, o.ascending ? "ASC" : "DESC");
  if (where) {
    std::print("where: ");
    where->print();
    std::print("\n");
  }
}

void Expression::print() const {
  switch (kind) {
  case Expression::Kind::Comparison:
    std::print("({} <op {}> {})", left.text, static_cast<int>(operator_),
               right.text);
    break;
  case Expression::Kind::And:
    std::print("(");
    left_side->print();
    std::print(" AND ");
    right_side->print();
    std::print(")");
    break;
  case Expression::Kind::Or:
    std::print("(");
    left_side->print();
    std::print(" OR ");
    right_side->print();
    std::print(")");
    break;
  case Expression::Kind::Not:
    std::print("(NOT ");
    left_side->print();
    std::print(")");
    break;
  case Expression::Kind::IsNull:
    std::print("({} IS NULL)", left.text);
    break;
  case Expression::Kind::IsNotNull:
    std::print("({} IS NOT NULL)", left.text);
    break;
  default:
    std::print("?");
  }
}
