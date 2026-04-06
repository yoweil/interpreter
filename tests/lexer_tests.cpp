#include <gtest/gtest.h>

#include <memory>
#include <vector>

#include "../src/lexer/lexer.hpp"

class LexerTest : public ::testing::Test {
   protected:
    std::vector<std::unique_ptr<Token>> tokenize(const std::string& source) {
        Lexer lexer(source);
        return lexer.tokenize();
    }

    template <typename T>
    void expectTokenType(const Token* token) {
        ASSERT_NE(token, nullptr);
        EXPECT_TRUE(token->is<T>())
            << "Expected token type: " << typeid(T).name()
            << ", got: " << token->getTypeName();
    }
};

TEST_F(LexerTest, TokenizeInteger) {
    auto tokens = tokenize("123");

    ASSERT_EQ(tokens.size(), 2);

    expectTokenType<NumberToken>(tokens[0].get());
    auto numberToken = tokens[0]->as<NumberToken>();
    EXPECT_EQ(numberToken->getValue(), 123.0);
    EXPECT_EQ(numberToken->getLexeme(), "123");

    expectTokenType<EOFToken>(tokens[1].get());
}

TEST_F(LexerTest, TokenizeFloat) {
    auto tokens = tokenize("3.14");

    ASSERT_EQ(tokens.size(), 2);

    expectTokenType<NumberToken>(tokens[0].get());
    auto numberToken = tokens[0]->as<NumberToken>();
    EXPECT_DOUBLE_EQ(numberToken->getValue(), 3.14);
    EXPECT_EQ(numberToken->getLexeme(), "3.14");
}

TEST_F(LexerTest, TokenizeScientificNotation) {
    auto tokens = tokenize("1.23e-4");

    ASSERT_EQ(tokens.size(), 2);

    expectTokenType<NumberToken>(tokens[0].get());
    auto numberToken = tokens[0]->as<NumberToken>();
    EXPECT_DOUBLE_EQ(numberToken->getValue(), 1.23e-4);
    EXPECT_EQ(numberToken->getLexeme(), "1.23e-4");
}

TEST_F(LexerTest, TokenizeScientificNotationUppercase) {
    auto tokens = tokenize("2E+5");

    ASSERT_EQ(tokens.size(), 2);

    expectTokenType<NumberToken>(tokens[0].get());
    auto numberToken = tokens[0]->as<NumberToken>();
    EXPECT_DOUBLE_EQ(numberToken->getValue(), 2E+5);
    EXPECT_EQ(numberToken->getLexeme(), "2E+5");
}

TEST_F(LexerTest, TokenizeSimpleString) {
    auto tokens = tokenize("\"hello world\"");

    ASSERT_EQ(tokens.size(), 2);

    expectTokenType<StringToken>(tokens[0].get());
    auto stringToken = tokens[0]->as<StringToken>();
    EXPECT_EQ(stringToken->getValue(), "hello world");
    EXPECT_EQ(stringToken->getLexeme(), "\"hello world\"");
}

TEST_F(LexerTest, TokenizeStringWithEscapes) {
    auto tokens = tokenize("\"hello\\nworld\\t!\"");

    ASSERT_EQ(tokens.size(), 2);

    expectTokenType<StringToken>(tokens[0].get());
    auto stringToken = tokens[0]->as<StringToken>();
    EXPECT_EQ(stringToken->getValue(), "hello\nworld\t!");
    EXPECT_EQ(stringToken->getLexeme(), "\"hello\\nworld\\t!\"");
}

TEST_F(LexerTest, TokenizeStringWithQuotes) {
    auto tokens = tokenize("\"Some \\\"string\\\" type\"");

    ASSERT_EQ(tokens.size(), 2);

    expectTokenType<StringToken>(tokens[0].get());
    auto stringToken = tokens[0]->as<StringToken>();
    EXPECT_EQ(stringToken->getValue(), "Some \"string\" type");
}

TEST_F(LexerTest, TokenizeUnterminatedString) {
    auto tokens = tokenize("\"unterminated string");

    ASSERT_EQ(tokens.size(), 2);

    expectTokenType<InvalidToken>(tokens[0].get());
    auto invalidToken = tokens[0]->as<InvalidToken>();
    EXPECT_EQ(invalidToken->getErrorMessage(), "Unterminated string");
}

TEST_F(LexerTest, TokenizeIdentifier) {
    auto tokens = tokenize("myVariable");

    ASSERT_EQ(tokens.size(), 2);

    expectTokenType<IdentifierToken>(tokens[0].get());
    auto identifierToken = tokens[0]->as<IdentifierToken>();
    EXPECT_EQ(identifierToken->getName(), "myVariable");
}

TEST_F(LexerTest, TokenizeKeywords) {
    auto tokens = tokenize("if then else end while for function return");

    ASSERT_EQ(tokens.size(), 9);

    std::vector<std::string> expectedKeywords = {
        "if", "then", "else", "end", "while", "for", "function", "return"};

    for (size_t i = 0; i < expectedKeywords.size(); ++i) {
        expectTokenType<KeywordToken>(tokens[i].get());
        auto keywordToken = tokens[i]->as<KeywordToken>();
        EXPECT_EQ(keywordToken->getKeyword(), expectedKeywords[i]);
    }
}

TEST_F(LexerTest, TokenizeBooleans) {
    auto tokens = tokenize("true false");

    ASSERT_EQ(tokens.size(), 3);

    expectTokenType<BooleanToken>(tokens[0].get());
    auto trueToken = tokens[0]->as<BooleanToken>();
    EXPECT_TRUE(trueToken->getValue());

    expectTokenType<BooleanToken>(tokens[1].get());
    auto falseToken = tokens[1]->as<BooleanToken>();
    EXPECT_FALSE(falseToken->getValue());
}

TEST_F(LexerTest, TokenizeNil) {
    auto tokens = tokenize("nil");

    ASSERT_EQ(tokens.size(), 2);

    expectTokenType<NilToken>(tokens[0].get());
    EXPECT_EQ(tokens[0]->getLexeme(), "nil");
}

TEST_F(LexerTest, TokenizeArithmeticOperators) {
    auto tokens = tokenize("+ - * / % ^");

    ASSERT_EQ(tokens.size(), 7);

    std::vector<std::string> expectedOps = {"+", "-", "*", "/", "%", "^"};

    for (size_t i = 0; i < expectedOps.size(); ++i) {
        expectTokenType<OperatorToken>(tokens[i].get());
        auto opToken = tokens[i]->as<OperatorToken>();
        EXPECT_EQ(
            opToken->getOperator(),
            expectedOps[i]);
        EXPECT_TRUE(opToken->isArithmetic());
    }
}

TEST_F(LexerTest, TokenizeComparisonOperators) {
    auto tokens = tokenize("== != < > <= >=");

    ASSERT_EQ(tokens.size(), 7);

    std::vector<std::string> expectedOps = {"==", "!=", "<", ">", "<=", ">="};

    for (size_t i = 0; i < expectedOps.size(); ++i) {
        expectTokenType<OperatorToken>(tokens[i].get());
        auto opToken = tokens[i]->as<OperatorToken>();
        EXPECT_EQ(opToken->getOperator(), expectedOps[i]);
        EXPECT_TRUE(opToken->isComparison());
    }
}

TEST_F(LexerTest, TokenizeAssignmentOperators) {
    auto tokens = tokenize("= += -= *= /= %= ^=");

    ASSERT_EQ(tokens.size(), 8);

    std::vector<std::string> expectedOps = {
        "=", "+=", "-=", "*=", "/=", "%=", "^="};

    for (size_t i = 0; i < expectedOps.size(); ++i) {
        expectTokenType<OperatorToken>(tokens[i].get());
        auto opToken = tokens[i]->as<OperatorToken>();
        EXPECT_EQ(opToken->getOperator(), expectedOps[i]);
        EXPECT_TRUE(opToken->isAssignment());
    }
}

TEST_F(LexerTest, TokenizeLogicalOperators) {
    auto tokens = tokenize("and or not");

    ASSERT_EQ(tokens.size(), 4);

    std::vector<std::string> expectedOps = {"and", "or", "not"};

    for (size_t i = 0; i < expectedOps.size(); ++i) {
        expectTokenType<OperatorToken>(tokens[i].get());
        auto opToken = tokens[i]->as<OperatorToken>();
        EXPECT_EQ(opToken->getOperator(), expectedOps[i]);
        EXPECT_TRUE(opToken->isLogical());
    }
}

TEST_F(LexerTest, TokenizeDelimiters) {
    auto tokens = tokenize("( ) [ ] , :");

    ASSERT_EQ(tokens.size(), 7);

    std::vector<char> expectedDelims = {'(', ')', '[', ']', ',', ':'};

    for (size_t i = 0; i < expectedDelims.size(); ++i) {
        expectTokenType<DelimiterToken>(tokens[i].get());
        auto delimToken = tokens[i]->as<DelimiterToken>();
        EXPECT_EQ(delimToken->getDelimiter(), expectedDelims[i]);
    }
}

TEST_F(LexerTest, SkipWhitespace) {
    auto tokens = tokenize("   123   \t\n   456   ");

    ASSERT_EQ(tokens.size(), 3);

    expectTokenType<NumberToken>(tokens[0].get());
    EXPECT_EQ(tokens[0]->as<NumberToken>()->getValue(), 123.0);

    expectTokenType<NumberToken>(tokens[1].get());
    EXPECT_EQ(tokens[1]->as<NumberToken>()->getValue(), 456.0);
}

TEST_F(LexerTest, SkipComments) {
    auto tokens = tokenize("123 // это комментарий\n456");

    ASSERT_EQ(tokens.size(), 3);

    expectTokenType<NumberToken>(tokens[0].get());
    EXPECT_EQ(tokens[0]->as<NumberToken>()->getValue(), 123.0);

    expectTokenType<NumberToken>(tokens[1].get());
    EXPECT_EQ(tokens[1]->as<NumberToken>()->getValue(), 456.0);
}

TEST_F(LexerTest, TokenPosition) {
    auto tokens = tokenize("123\n\"hello\"");

    ASSERT_EQ(tokens.size(), 3);

    auto numberToken = tokens[0].get();
    EXPECT_EQ(numberToken->getLine(), 1);
    EXPECT_EQ(numberToken->getColumn(), 1);

    auto stringToken = tokens[1].get();
    EXPECT_EQ(stringToken->getLine(), 2);
    EXPECT_EQ(stringToken->getColumn(), 1);
}

TEST_F(LexerTest, TokenizeSimpleExpression) {
    auto tokens = tokenize("x = 42 + 3.14");

    ASSERT_EQ(tokens.size(), 6);

    expectTokenType<IdentifierToken>(tokens[0].get());
    EXPECT_EQ(tokens[0]->as<IdentifierToken>()->getName(), "x");

    expectTokenType<OperatorToken>(tokens[1].get());
    EXPECT_EQ(tokens[1]->as<OperatorToken>()->getOperator(), "=");

    expectTokenType<NumberToken>(tokens[2].get());
    EXPECT_EQ(tokens[2]->as<NumberToken>()->getValue(), 42.0);

    expectTokenType<OperatorToken>(tokens[3].get());
    EXPECT_EQ(tokens[3]->as<OperatorToken>()->getOperator(), "+");

    expectTokenType<NumberToken>(tokens[4].get());
    EXPECT_EQ(tokens[4]->as<NumberToken>()->getValue(), 3.14);
}

TEST_F(LexerTest, TokenizeFunctionCall) {
    auto tokens = tokenize("print(\"Hello, world!\")");

    ASSERT_EQ(tokens.size(), 5);

    expectTokenType<IdentifierToken>(tokens[0].get());
    EXPECT_EQ(tokens[0]->as<IdentifierToken>()->getName(), "print");

    expectTokenType<DelimiterToken>(tokens[1].get());
    EXPECT_EQ(tokens[1]->as<DelimiterToken>()->getDelimiter(), '(');

    expectTokenType<StringToken>(tokens[2].get());
    EXPECT_EQ(tokens[2]->as<StringToken>()->getValue(), "Hello, world!");

    expectTokenType<DelimiterToken>(tokens[3].get());
    EXPECT_EQ(tokens[3]->as<DelimiterToken>()->getDelimiter(), ')');

    expectTokenType<EOFToken>(tokens[4].get());
}

TEST_F(LexerTest, TokenizeIfStatement) {
    auto tokens = tokenize("if x > 0 then print(\"positive\") end if");

    std::vector<std::string> expectedTypes = {
        "KeywordToken", "IdentifierToken", "OperatorToken", "NumberToken",
        "KeywordToken", "IdentifierToken", "DelimiterToken", "StringToken",
        "DelimiterToken", "KeywordToken", "KeywordToken"};

    ASSERT_EQ(tokens.size(), expectedTypes.size() + 1);

    for (size_t i = 0; i < expectedTypes.size(); ++i) {
        EXPECT_EQ(tokens[i]->getTypeName(), expectedTypes[i])
            << "Token " << i << " has wrong type";
    }
}

TEST_F(LexerTest, InvalidCharacter) {
    auto tokens = tokenize("123 @ 456");

    ASSERT_EQ(tokens.size(), 4);

    expectTokenType<NumberToken>(tokens[0].get());
    expectTokenType<InvalidToken>(tokens[1].get());
    expectTokenType<NumberToken>(tokens[2].get());
    expectTokenType<EOFToken>(tokens[3].get());
}

TEST_F(LexerTest, EmptyInput) {
    auto tokens = tokenize("");

    ASSERT_EQ(tokens.size(), 1);
    expectTokenType<EOFToken>(tokens[0].get());
}

TEST_F(LexerTest, OnlyWhitespace) {
    auto tokens = tokenize("   \t\n   ");

    ASSERT_EQ(tokens.size(), 1);
    expectTokenType<EOFToken>(tokens[0].get());
}

TEST_F(LexerTest, OnlyComment) {
    auto tokens = tokenize("// это только комментарий");

    ASSERT_EQ(tokens.size(), 1);
    expectTokenType<EOFToken>(tokens[0].get());
}

TEST_F(LexerTest, TestTokenMethods) {
    auto tokens = tokenize("42 \"hello\" true nil + if");

    ASSERT_GE(tokens.size(), 6);

    EXPECT_TRUE(tokens[0]->isNumber());
    EXPECT_TRUE(tokens[1]->isString());
    EXPECT_TRUE(tokens[2]->isBoolean());
    EXPECT_TRUE(tokens[3]->isNil());
    EXPECT_TRUE(tokens[4]->isOperator());
    EXPECT_TRUE(tokens[5]->isKeyword());
}