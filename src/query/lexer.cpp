#include <cctype>
#include <query/lexer.hpp>
#include <stdexcept>
#include <string>
#include <vector>

std::vector<Token> Lexer::tokenize(std::string_view query) {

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
      tokens.push_back(lexQuoted('\'', TokenType::String));
    else if (c == '[')
      tokens.push_back(lexQuoted(']', TokenType::Identifier));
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

Token Lexer::lexNumber() {
  const size_t start = position;

  if (current() == '-')
    position++;
  while (std::isdigit(current()))
    position++;

  if (current() == '.' && std::isdigit(peek())) {
    position++;
    while (std::isdigit(current()))
      position++;
  }

  return {TokenType::Number, source.substr(start, position - start), start};
}

Token Lexer::lexIdentifierOrKeyword() {
  const size_t start = position;

  while (std::isalnum(current()) || current() == '_')
    position++;

  const auto text = source.substr(start, position - start);
  std::string upper(text);
  for (char &ch : upper)
    ch = std::toupper(static_cast<unsigned char>(ch));
  const auto it = keywords.find(upper);
  const auto type = (it != keywords.end()) ? it->second : TokenType::Identifier;
  return {type, text, start};
}

Token Lexer::lexQuoted(char closing, TokenType type) {
  const size_t start = position;
  position++; // skip opening ' or [
  const size_t content_start = position;
  const char *what =
      type == TokenType::String ? "string" : "bracketed identifier";

  while (current() != closing) {
    if (position >= source.size())
      throw std::runtime_error(std::string("Unterminated ") + what +
                               " starting at position " +
                               std::to_string(start));
    position++;
  }

  const auto text = source.substr(content_start, position - content_start);
  position++; // skip closing ' or ]

  if (type == TokenType::Identifier && text.empty())
    throw std::runtime_error("Empty bracketed identifier at position " +
                             std::to_string(start));

  return {type, text, start};
}

Token Lexer::lexSymbol() {
  const size_t start = position;
  const auto c = current();
  const auto next = peek();
  TokenType type;
  size_t length = 1;

  switch (c) {
  case '*':
    type = TokenType::Star;
    break;
  case ',':
    type = TokenType::Comma;
    break;
  case '(':
    type = TokenType::LeftParen;
    break;
  case ')':
    type = TokenType::RightParen;
    break;
  case ';':
    type = TokenType::Semicolon;
    break;
  case '=':
    type = TokenType::Equal;
    break;

  case '<':
    if (next == '=') {
      type = TokenType::LessEqual;
      length = 2;
    } else if (next == '>') {
      type = TokenType::NotEqual;
      length = 2;
    } else
      type = TokenType::Less;
    break;

  case '>':
    if (next == '=') {
      type = TokenType::GreaterEqual;
      length = 2;
    } else
      type = TokenType::Greater;
    break;

  case '!':
    if (next == '=') {
      type = TokenType::NotEqual;
      length = 2;
      break;
    }
    [[fallthrough]]; // '!' standing alone is meant to error!

  default:
    throw std::runtime_error("Unexpected character at position " +
                             std::to_string(start) + ": '" +
                             std::string(1, static_cast<char>(c)) + "'");
  }

  position += length;
  return {type, source.substr(start, length), start};
}