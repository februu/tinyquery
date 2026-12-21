#include <cstdlib>
#include <print>
#include <query/lexer.hpp>
#include <query/parser.hpp>

void printExpression(const Expression &e) {
  switch (e.kind) {
  case Expression::Kind::Comparison:
    std::print("({} <op {}> {})", e.left.text, static_cast<int>(e.operator_),
               e.right.text);
    break;
  case Expression::Kind::And:
    std::print("(");
    printExpression(*e.left_side);
    std::print(" AND ");
    printExpression(*e.right_side);
    std::print(")");
    break;
  case Expression::Kind::Or:
    std::print("(");
    printExpression(*e.left_side);
    std::print(" OR ");
    printExpression(*e.right_side);
    std::print(")");
    break;
  case Expression::Kind::Not:
    std::print("(NOT ");
    printExpression(*e.left_side);
    std::print(")");
    break;
  case Expression::Kind::IsNull:
    std::print("({} IS NULL)", e.left.text);
    break;
  case Expression::Kind::IsNotNull:
    std::print("({} IS NOT NULL)", e.left.text);
    break;
  default:
    std::print("?");
  }
}

int main(int argc, char *argv[]) {

  if (argc < 2)
    exit(1);

  // load csv into memory, we need to detect schema and types

  // parse sql query from args, some AST
  const auto q = Parser(Lexer{}.tokenize(argv[1])).parse();
  std::print("select all? {}\n", q.selectAll);
  std::print("columns? {}\n", q.columns);
  if (q.limit.has_value())
    std::print("{}\n", q.limit.value());
  for (const auto &o : q.order_by)
    std::print("order by {} {}\n", o.column, o.ascending ? "ASC" : "DESC");
  if (q.where) {
    std::print("where: ");
    printExpression(*q.where);
    std::print("\n");
  }

  // execute query - implement a query engine (interpreter) that will process
  // the query object

  // return results to file or stdout that can be piped

  return EXIT_SUCCESS;
}
