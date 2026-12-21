#include <cstdio>
#include <cstdlib>
#include <print>
#include <query/parser.hpp>
#include <query/query.hpp>

int main(int argc, char *argv[]) {

  if (argc < 2)
    return EXIT_FAILURE;

  // load csv into memory, we need to detect schema and types

  // parse sql query from args
  const auto query = Parser{}.parse(argv[1]);
  if (!query) {
    std::print(stderr, "Invalid query: {}\n", query.error());
    return EXIT_FAILURE;
  }
  query->print();

  // execute query - implement a query engine (interpreter) that will
  // process the query object

  // return results to file or stdout that can be piped

  return EXIT_SUCCESS;
}
