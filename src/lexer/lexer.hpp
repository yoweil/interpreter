#pragma once
#include <memory>
#include <string>
#include <unordered_set>
#include <vector>

#include "tokens.hpp"

class Lexer {
   private:
    std::string source;
    size_t current = 0;
    size_t line = 1;
    size_t column = 1;

    char peek(size_t offset = 0) const;
    char advance();
    bool isAtEnd() const;

    void skipWhitespace();
    void skipComment();

    bool isDigit(char c) const;
    bool isAlpha(char c) const;
    bool isAlphaNumeric(char c) const;
    bool isOperatorChar(char c) const;
    bool isKeyword(const std::string& text) const;

    std::unique_ptr<Token> makeNumber();
    std::unique_ptr<Token> makeString();
    std::unique_ptr<Token> makeIdentifier();
    std::unique_ptr<Token> makeOperator();
    std::unique_ptr<Token> makeDelimiter();

   public:
    explicit Lexer(std::string source);

    std::unique_ptr<Token> nextToken();
    std::vector<std::unique_ptr<Token>> tokenize();
};