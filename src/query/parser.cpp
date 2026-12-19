#include <charconv>
#include <query/parser.hpp>
#include <stdexcept>
#include <string>

Query Parser::parse() {
  Query query;

  expect(TokenType::Select, "SELECT");
  parseColumns(query);

  if (match(TokenType::Limit))
    parseLimit(query);

  match(TokenType::Semicolon); // optional ;
  expect(TokenType::End, "end of query");
  return query;
}

// == PARSING FUNCTIONS ==

void Parser::parseColumns(Query &query) {
  if (match(TokenType::Star)) {
    query.selectAll = true;
    return;
  }
  do {
    const Token &name = expect(TokenType::Identifier, "a column name");
    query.columns.emplace_back(name.text);
  } while (match(TokenType::Comma));
}

void Parser::parseLimit(Query &query) {
  const Token &number = expect(TokenType::Number, "a number after LIMIT");
  const char *last = number.text.data() + number.text.size();

  size_t value = 0;
  const auto [end, error] = std::from_chars(number.text.data(), last, value);

  if (error != std::errc{} || end != last)
    throw std::runtime_error("LIMIT must be a whole number, got '" +
                             std::string(number.text) + "'");

  query.limit = value;
}

// == HELPERS ==

bool Parser::check(TokenType type) const { return tokens[pos].type == type; }

bool Parser::match(TokenType type) {
  if (!check(type))
    return false;
  pos++;
  return true;
}

const Token &Parser::expect(TokenType type, const char *what) {
  if (!check(type)) {
    const Token &got = tokens[pos];
    throw std::runtime_error("Expected " + std::string(what) + " at position " +
                             std::to_string(got.position) + ", got '" +
                             std::string(got.text) + "'");
  }
  return tokens[pos++];
}