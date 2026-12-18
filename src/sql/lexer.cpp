#include <cctype>
#include <sql/lexer.hpp>
#include <stdexcept>
#include <string>
#include <vector>

std::vector<Token> Lexer::tokenize(const std::string_view query) {

  source = query;
  position = 0;
  std::vector<Token> tokens;

  while (position < source.size()) {
    const auto c = current();

    if (std::isspace(c)) {
      position++;
      continue;
    }

    if (std::isdigit(c) || (c == '-' && std::isdigit(peek())))
      tokens.push_back(lexNumber());
    else if (std::isalpha(c) || c == '_')
      tokens.push_back(lexIdentifierOrKeyword());
    else if (c == '\'')
      tokens.push_back(lexString());
    else
      tokens.push_back(lexSymbol());
  }

  tokens.emplace_back(TokenType::End, "", source.size());
  return tokens;
}

unsigned char Lexer::current() const {
  if (position >= source.size()) {
    return '\0';
  }
  return static_cast<unsigned char>(source[position]);
}

unsigned char Lexer::peek() const {
  if (position + 1 >= source.size()) {
    return '\0';
  }
  return static_cast<unsigned char>(source[position + 1]);
}

// throw std::runtime_error("Unexpected character at position " +
//                              std::to_string(position) + ": " +
//                              std::string(1, static_cast<char>(c)));

Token Lexer::lexNumber() {}

Token Lexer::lexIdentifierOrKeyword() {}

Token Lexer::lexString() {}

Token Lexer::lexSymbol() {}