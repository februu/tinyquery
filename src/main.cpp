#include <cstdlib>
#include <print>
#include <query/lexer.hpp>
#include <query/parser.hpp>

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

  // execute query - we need to implement a query engine that can handle basic
  // SQL operations like SELECT, WHERE

  // return results to file or stdout that can be piped

  return EXIT_SUCCESS;
}
