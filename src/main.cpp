#include <cstdio>
#include <cstdlib>
#include <print>
#include <query/parser.hpp>
#include <query/query.hpp>

int main(int argc, char *argv[]) {

  // 1. load csv into memory, we need to detect schema and types

  // 2. parse sql query from args
  if (argc < 2)
    return EXIT_FAILURE;

  const auto query = Parser{}.parse(argv[1]);
  if (!query) {
    std::print(stderr, "Invalid query: {}\n", query.error());
    return EXIT_FAILURE;
  }

  query->print();

  // 3. execute query - implement a query engine (interpreter) that will
  // process the query object and run it over the rows

  // 4. return results to stdout or file, implement nice CLI

  return EXIT_SUCCESS;
}
