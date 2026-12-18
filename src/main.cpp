#include <cstdlib>
#include <query/lexer.hpp>

int main(int argc, char *argv[]) {

  if (argc < 2)
    exit(1);

  // load csv into memory, we need to detect schema and types

  // parse sql query from args, some AST

  Lexer lexer;
  lexer.tokenize(argv[1]);

  // execute query - we need to implement a query engine that can handle basic
  // SQL operations like SELECT, WHERE

  // return results to file or stdout that can be piped

  return EXIT_SUCCESS;
}
