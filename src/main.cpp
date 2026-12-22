#include <cstdio>
#include <cstdlib>
#include <csv/csv.hpp>
#include <print>
#include <query/parser.hpp>
#include <query/query.hpp>

int main(int argc, char *argv[]) {

  if (argc < 3) {
    std::print(stderr, "Usage: tq <file.csv> <query>\n");
    return EXIT_FAILURE;
  }

  // 1. load csv into memory, we need to detect schema and types
  const auto table = load_csv(argv[1]);
  if (!table) {
    std::print(stderr, "CSV error: {}\n", table.error());
    return EXIT_FAILURE;
  }

  // 2. parse sql query from args

  const auto query = Parser{}.parse(argv[2]);
  if (!query) {
    std::print(stderr, "Query error: {}\n", query.error());
    return EXIT_FAILURE;
  }

  query->print();

  // 3. execute query - implement a query engine (interpreter) that will
  // process the query object and run it over the rows

  // 4. return results to stdout or file, implement nice CLI

  return EXIT_SUCCESS;
}
