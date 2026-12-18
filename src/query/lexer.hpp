#pragma once
#include <query/token.hpp>
#include <string_view>
#include <vector>

class Lexer {
public:
  std::vector<Token> tokenize(std::string_view query);

private:
  std::string_view source;
  size_t position = 0;

  unsigned char current() const;
  unsigned char peek() const;

  Token lexNumber();
  Token lexIdentifierOrKeyword();
  Token lexQuoted(char closing, TokenType type);
  Token lexSymbol();
};