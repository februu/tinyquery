#pragma once
#include <expected>
#include <memory>
#include <query/query.hpp>
#include <query/token.hpp>
#include <string>
#include <string_view>
#include <vector>

class Parser {
public:
  std::expected<Query, std::string> parse(std::string_view text);

private:
  std::vector<Token> tokens;
  size_t position = 0;

  // parsing functions
  Query parseQuery();
  void parseColumns(Query &query);
  void parseOrderBy(Query &query);
  void parseLimit(Query &query);
  void parseWhere(Query &query);
  std::unique_ptr<Expression> parseComparison();
  std::unique_ptr<Expression> parseOr();
  std::unique_ptr<Expression> parseAnd();
  std::unique_ptr<Expression> parseNot();
  std::unique_ptr<Expression> parseInnerExpression();
  Value parseValue();

  // helpers
  bool check(TokenType type) const;
  bool match(TokenType type);
  const Token &expect(TokenType type, const char *what);
};