#include <charconv>
#include <query/lexer.hpp>
#include <query/parser.hpp>
#include <stdexcept>
#include <string>

std::expected<Query, std::string> Parser::parse(std::string_view text) {
  try {
    tokens = Lexer{}.tokenize(text);
    position = 0;
    return parseQuery();
  } catch (const std::runtime_error &e) {
    return std::unexpected(e.what());
  }
}

Query Parser::parseQuery() {
  Query query;

  expect(TokenType::Select, "SELECT");
  parseColumns(query);

  if (match(TokenType::Where))
    parseWhere(query);

  if (match(TokenType::Order))
    parseOrderBy(query);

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
    const auto &name = expect(TokenType::Identifier, "a column name");
    query.columns.emplace_back(name.text);
  } while (match(TokenType::Comma));
}

void Parser::parseOrderBy(Query &query) {
  expect(TokenType::By, "BY after ORDER");

  do {
    const auto &name =
        expect(TokenType::Identifier, "a column name after ORDER BY");

    auto ascending = true;
    if (match(TokenType::Desc))
      ascending = false;
    else
      match(TokenType::Asc);

    query.order_by.push_back({std::string(name.text), ascending});
  } while (match(TokenType::Comma));
}

void Parser::parseLimit(Query &query) {
  const auto &number = expect(TokenType::Number, "a number after LIMIT");
  const auto *last = number.text.data() + number.text.size();

  size_t value = 0;
  const auto [end, error] = std::from_chars(number.text.data(), last, value);

  if (error != std::errc{} || end != last)
    throw std::runtime_error("LIMIT must be a whole number, got '" +
                             std::string(number.text) + "'");

  query.limit = value;
}

void Parser::parseWhere(Query &query) { query.where = parseOr(); }

static bool isComparisonOperator(TokenType type) {
  return type == TokenType::Equal || type == TokenType::NotEqual ||
         type == TokenType::Less || type == TokenType::LessEqual ||
         type == TokenType::Greater || type == TokenType::GreaterEqual;
}

std::unique_ptr<Expression> Parser::parseComparison() {
  auto expr = std::make_unique<Expression>();
  expr->left = parseValue();

  // value IS [NOT] NULL
  if (match(TokenType::Is)) {
    if (match(TokenType::Not))
      expr->kind = Expression::Kind::IsNotNull;
    else
      expr->kind = Expression::Kind::IsNull;

    expect(TokenType::Null, "NULL after IS");
    return expr;
  }

  // value op value
  expr->kind = Expression::Kind::Comparison;

  const Token &op = tokens[position];
  if (!isComparisonOperator(op.type))
    throw std::runtime_error("Expected =, !=, <, <=, > or >= at position " +
                             std::to_string(op.position) + ", got '" +
                             std::string(op.text) + "'");

  position++;
  expr->operator_ = op.type;
  expr->right = parseValue();

  return expr;
}

Value Parser::parseValue() {

  if (check(TokenType::Null))
    throw std::runtime_error(
        "Use IS NULL / IS NOT NULL to check for NULL, at position " +
        std::to_string(tokens[position].position));

  const Token &token = tokens[position];

  if (match(TokenType::Identifier))
    return {Value::Kind::Column, std::string(token.text)};
  if (match(TokenType::Number))
    return {Value::Kind::Number, std::string(token.text)};
  if (match(TokenType::String))
    return {Value::Kind::String, std::string(token.text)};

  throw std::runtime_error("Expected a column, number or string at position " +
                           std::to_string(token.position) + ", got '" +
                           std::string(token.text) + "'");
}

std::unique_ptr<Expression> Parser::parseOr() {
  auto left = parseAnd();

  while (match(TokenType::Or)) {
    auto node = std::make_unique<Expression>();
    node->kind = Expression::Kind::Or;
    node->left_side = std::move(left);
    node->right_side = parseAnd();
    left = std::move(node);
  }

  return left;
}

std::unique_ptr<Expression> Parser::parseAnd() {
  auto left = parseNot();

  while (match(TokenType::And)) {
    auto node = std::make_unique<Expression>();
    node->kind = Expression::Kind::And;
    node->left_side = std::move(left);
    node->right_side = parseNot();
    left = std::move(node);
  }

  return left;
}

std::unique_ptr<Expression> Parser::parseNot() {
  if (match(TokenType::Not)) {
    auto node = std::make_unique<Expression>();
    node->kind = Expression::Kind::Not;
    node->left_side = parseNot();
    return node;
  }

  return parseInnerExpression();
}

std::unique_ptr<Expression> Parser::parseInnerExpression() {
  if (match(TokenType::LeftParen)) {
    auto inside = parseOr();
    expect(TokenType::RightParen, "')'");
    return inside;
  }

  return parseComparison();
}

// == HELPERS ==

bool Parser::check(TokenType type) const {
  return tokens[position].type == type;
}

bool Parser::match(TokenType type) {
  if (!check(type))
    return false;
  position++;
  return true;
}

const Token &Parser::expect(TokenType type, const char *what) {
  if (!check(type)) {
    const auto &got = tokens[position];
    throw std::runtime_error("Expected " + std::string(what) + " at position " +
                             std::to_string(got.position) + ", got '" +
                             std::string(got.text) + "'");
  }
  return tokens[position++];
}