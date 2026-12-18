#pragma once
#include <string>
#include <string_view>
#include <unordered_map>

enum class TokenType {
  // Keywords
  Select,
  Where,
  Order,
  By,
  Asc,
  Desc,
  Limit,
  And,
  Or,
  Not,
  Is,
  Null,

  // Values
  Identifier,
  Number,
  String,

  // Comparison operators
  Equal,        // =
  NotEqual,     // != and <>
  Less,         // <
  LessEqual,    // <=
  Greater,      // >
  GreaterEqual, // >=

  // Punctuation
  Star,       // *
  Comma,      // ,
  LeftParen,  // (
  RightParen, // )
  Semicolon,  // ;

  // End of input
  End
};

static const std::unordered_map<std::string, TokenType> keywords = {
    {"SELECT", TokenType::Select}, {"WHERE", TokenType::Where},
    {"ORDER", TokenType::Order},   {"BY", TokenType::By},
    {"ASC", TokenType::Asc},       {"DESC", TokenType::Desc},
    {"LIMIT", TokenType::Limit},   {"AND", TokenType::And},
    {"OR", TokenType::Or},         {"NOT", TokenType::Not},
    {"IS", TokenType::Is},         {"NULL", TokenType::Null},
};

struct Token {
  TokenType type;
  std::string_view text;
  size_t position;
};

// Two-character operators: check for <=, >=, != and <> before < and >. A ! on
// its own is an error. Minus sign: it's only valid directly before a digit, as
// part of a Number. End: always add it last, so the parser can look at the
// current token without checking bounds.