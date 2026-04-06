#include <gtest/gtest.h>

#include "../src/lexer/lexer.hpp"
#include "../src/parser/parser.hpp"

class StatusCheck : public ::testing::Test {
   protected:
    void testParsing(const std::string& name, const std::string& code) {
        std::cout << "\n=== TESTING: " << name << " ===" << std::endl;
        std::cout << "Code: " << code << std::endl;

        try {
            Lexer lexer(code);
            auto tokens = lexer.tokenize();
            Parser parser(std::move(tokens));
            auto program = parser.parse();

            if (program && program->getStatements().size() > 0) {
                std::cout << "SUCCESS: " << program->getStatements().size()
                          << " statements" << std::endl;
            } else {
                std::cout << "AILED: No statements parsed" << std::endl;
            }
        } catch (const std::exception& e) {
            std::cout << "ERROR: " << e.what() << std::endl;
        }
    }
};

TEST_F(StatusCheck, CheckAllFeatures) {
    testParsing("Arithmetic", "2 + 3 * 4");
    testParsing("Logical", "true && false || true");
    testParsing("Comparison", "x > 5 && y <= 10");

    testParsing("Assignment", "x = 42");
    testParsing("Compound Assignment", "x += 5");

    testParsing("If Statement", "if x > 0 then y = 1 end");
    testParsing("If-Else", "if x > 0 then y = 1 else y = 0 end");
    testParsing("While Loop", "while x > 0 do x = x - 1 end");
    testParsing("For Loop", "for i in [1, 2, 3] do print(i) end for");

    testParsing("Function Definition", "function add(a, b) return a + b end");
    testParsing("Function Call", "result = add(5, 3)");

    testParsing("List Literal", "[1, 2, 3]");
    testParsing("List Access", "arr[0]");

    testParsing("Unary Minus", "-x");
    testParsing("Logical Not", "!flag");
}

class ComprehensiveParserTest : public ::testing::Test {
   protected:
    std::unique_ptr<Program> parseString(const std::string& source) {
        Lexer lexer(source);
        auto tokens = lexer.tokenize();
        Parser parser(std::move(tokens));
        return parser.parse();
    }

    void expectStatementType(const std::unique_ptr<Program>& program,
                             size_t index, const std::string& expectedType) {
        ASSERT_LT(index, program->getStatements().size());
        auto* stmt = program->getStatements()[index].get();
        EXPECT_EQ(stmt->getTypeName(), expectedType);
    }

    void expectExpressionType(const std::unique_ptr<Expression>& expr,
                              const std::string& expectedType) {
        ASSERT_NE(expr, nullptr);
        EXPECT_EQ(expr->getTypeName(), expectedType);
    }
};

class SimpleForTest : public ::testing::Test {
   protected:
    void testForParsing(const std::string& source) {
        std::cout << "Testing FOR: " << source << std::endl;

        try {
            Lexer lexer(source);
            auto tokens = lexer.tokenize();

            std::cout << "Tokens produced: " << tokens.size() << std::endl;
            for (size_t i = 0; i < tokens.size(); ++i) {
                auto* token = tokens[i].get();
                std::cout << "Token " << i << ": " << token->getTypeName();

                if (auto* kwToken = token->as<KeywordToken>()) {
                    std::cout << " (keyword: " << kwToken->getKeyword() << ")";
                } else if (auto* idToken = token->as<IdentifierToken>()) {
                    std::cout << " (id: " << idToken->getName() << ")";
                } else if (auto* delimToken = token->as<DelimiterToken>()) {
                    std::cout << " (delim: " << delimToken->getDelimiter()
                              << ")";
                }

                std::cout << std::endl;
            }

            Parser parser(std::move(tokens));
            auto program = parser.parse();

            if (program) {
                std::cout << "SUCCESS: Program parsed with "
                          << program->getStatements().size() << " statements"
                          << std::endl;
            } else {
                std::cout << "FAILED: Parser returned nullptr" << std::endl;
            }

        } catch (const std::exception& e) {
            std::cout << "EXCEPTION: " << e.what() << std::endl;
        }
    }
};

TEST_F(SimpleForTest, TestBasicFor) {
    testForParsing("for i in x do y = 1 end for");
}

TEST_F(SimpleForTest, TestForWithList) {
    testForParsing("for i in [1] do x = 2 end for");
}

TEST_F(SimpleForTest, TestForTokens) {
    testForParsing("for");
    testForParsing("for i");
    testForParsing("for i in");
    testForParsing("for i in x");
    testForParsing("for i in x do");
}

TEST_F(ComprehensiveParserTest, ParseAllLiterals) {
    auto program = parseString("42 3.14 \"hello\" true false nil");

    ASSERT_NE(program, nullptr);
    EXPECT_EQ(program->getStatements().size(), 6);

    expectStatementType(program, 0, "ExpressionStatement");
    expectStatementType(program, 1, "ExpressionStatement");
    expectStatementType(program, 2, "ExpressionStatement");
    expectStatementType(program, 3, "ExpressionStatement");
    expectStatementType(program, 4, "ExpressionStatement");
    expectStatementType(program, 5, "ExpressionStatement");
}

TEST_F(ComprehensiveParserTest, ParseNumberLiterals) {
    auto program = parseString("42");

    ASSERT_NE(program, nullptr);
    EXPECT_EQ(program->getStatements().size(), 1);

    auto* stmt = program->getStatements()[0].get();
    EXPECT_EQ(stmt->getTypeName(), "ExpressionStatement");

    auto* exprStmt = static_cast<ExpressionStatement*>(stmt);
    const auto& expr = exprStmt->getExpression();
    EXPECT_EQ(expr->getTypeName(), "NumberLiteral");

    auto* numLit = static_cast<const NumberLiteral*>(expr.get());
    EXPECT_EQ(numLit->getValue(), 42.0);
}

TEST_F(ComprehensiveParserTest, ParseStringLiterals) {
    auto program = parseString("\"hello world\"");

    ASSERT_NE(program, nullptr);
    EXPECT_EQ(program->getStatements().size(), 1);

    auto* stmt = program->getStatements()[0].get();
    auto* exprStmt = static_cast<ExpressionStatement*>(stmt);
    const auto& expr = exprStmt->getExpression();
    EXPECT_EQ(expr->getTypeName(), "StringLiteral");

    auto* strLit = static_cast<const StringLiteral*>(expr.get());
    EXPECT_EQ(strLit->getValue(), "hello world");
}

TEST_F(ComprehensiveParserTest, ParseBooleanLiterals) {
    auto program = parseString("true false");

    ASSERT_NE(program, nullptr);
    EXPECT_EQ(program->getStatements().size(), 2);

    auto* stmt1 = program->getStatements()[0].get();
    auto* exprStmt1 = static_cast<ExpressionStatement*>(stmt1);
    const auto& expr1 = exprStmt1->getExpression();
    EXPECT_EQ(expr1->getTypeName(), "BooleanLiteral");

    auto* boolLit1 = static_cast<const BooleanLiteral*>(expr1.get());
    EXPECT_TRUE(boolLit1->getValue());

    auto* stmt2 = program->getStatements()[1].get();
    auto* exprStmt2 = static_cast<ExpressionStatement*>(stmt2);
    const auto& expr2 = exprStmt2->getExpression();
    EXPECT_EQ(expr2->getTypeName(), "BooleanLiteral");

    auto* boolLit2 = static_cast<const BooleanLiteral*>(expr2.get());
    EXPECT_FALSE(boolLit2->getValue());
}

TEST_F(ComprehensiveParserTest, ParseSimpleArithmetic) {
    std::vector<std::pair<std::string, std::string>> testCases = {
        {"5 + 3", "+"}, {"10 - 4", "-"}, {"6 * 7", "*"}, {"15 / 3", "/"}, {"17 % 5", "%"}, {"2 ^ 8", "^"}};

    for (const auto& testCase : testCases) {
        auto program = parseString(testCase.first);

        ASSERT_NE(program, nullptr) << "Failed to parse: " << testCase.first;
        EXPECT_EQ(program->getStatements().size(), 1);

        auto* stmt = program->getStatements()[0].get();
        auto* exprStmt = static_cast<ExpressionStatement*>(stmt);
        const auto& expr = exprStmt->getExpression();
        EXPECT_EQ(expr->getTypeName(), "BinaryOperation");

        auto* binOp = static_cast<const BinaryOperation*>(expr.get());
        EXPECT_EQ(binOp->getOperator(), testCase.second)
            << "Wrong operator for: " << testCase.first;
    }
}

TEST_F(ComprehensiveParserTest, ParseArithmeticPrecedence) {
    auto program = parseString("2 + 3 * 4");

    ASSERT_NE(program, nullptr);
    EXPECT_EQ(program->getStatements().size(), 1);

    auto* stmt = program->getStatements()[0].get();
    auto* exprStmt = static_cast<ExpressionStatement*>(stmt);
    const auto& expr = exprStmt->getExpression();
    EXPECT_EQ(expr->getTypeName(), "BinaryOperation");

    auto* binOp = static_cast<const BinaryOperation*>(expr.get());
    EXPECT_EQ(binOp->getOperator(), "+");

    EXPECT_EQ(binOp->getLeft()->getTypeName(), "NumberLiteral");

    EXPECT_EQ(binOp->getRight()->getTypeName(), "BinaryOperation");
    auto* rightOp =
        static_cast<const BinaryOperation*>(binOp->getRight().get());
    EXPECT_EQ(rightOp->getOperator(), "*");
}

TEST_F(ComprehensiveParserTest, ParseParentheses) {
    auto program = parseString("(2 + 3) * 4");

    ASSERT_NE(program, nullptr);
    EXPECT_EQ(program->getStatements().size(), 1);

    auto* stmt = program->getStatements()[0].get();
    auto* exprStmt = static_cast<ExpressionStatement*>(stmt);
    const auto& expr = exprStmt->getExpression();
    EXPECT_EQ(expr->getTypeName(), "BinaryOperation");

    auto* binOp = static_cast<const BinaryOperation*>(expr.get());
    EXPECT_EQ(binOp->getOperator(), "*");

    EXPECT_EQ(binOp->getLeft()->getTypeName(), "BinaryOperation");
    auto* leftOp = static_cast<const BinaryOperation*>(binOp->getLeft().get());
    EXPECT_EQ(leftOp->getOperator(), "+");

    EXPECT_EQ(binOp->getRight()->getTypeName(), "NumberLiteral");
}

TEST_F(ComprehensiveParserTest, ParseLogicalOperators) {
    std::vector<std::pair<std::string, std::string>> testCases = {
        {"true and false", "and"},
        {"true or false", "or"},
        {"true && false", "&&"},
        {"true || false", "||"}};

    for (const auto& testCase : testCases) {
        auto program = parseString(testCase.first);

        ASSERT_NE(program, nullptr) << "Failed to parse: " << testCase.first;
        EXPECT_EQ(program->getStatements().size(), 1);

        auto* stmt = program->getStatements()[0].get();
        auto* exprStmt = static_cast<ExpressionStatement*>(stmt);
        const auto& expr = exprStmt->getExpression();
        EXPECT_EQ(expr->getTypeName(), "BinaryOperation");

        auto* binOp = static_cast<const BinaryOperation*>(expr.get());
        EXPECT_EQ(binOp->getOperator(), testCase.second)
            << "Wrong operator for: " << testCase.first;
    }
}

TEST_F(ComprehensiveParserTest, ParseComparisonOperators) {
    std::vector<std::pair<std::string, std::string>> testCases = {
        {"5 == 5", "=="}, {"5 != 3", "!="}, {"5 > 3", ">"}, {"3 < 5", "<"}, {"5 >= 5", ">="}, {"3 <= 5", "<="}};

    for (const auto& testCase : testCases) {
        auto program = parseString(testCase.first);

        ASSERT_NE(program, nullptr) << "Failed to parse: " << testCase.first;
        EXPECT_EQ(program->getStatements().size(), 1);

        auto* stmt = program->getStatements()[0].get();
        auto* exprStmt = static_cast<ExpressionStatement*>(stmt);
        const auto& expr = exprStmt->getExpression();
        EXPECT_EQ(expr->getTypeName(), "BinaryOperation");

        auto* binOp = static_cast<const BinaryOperation*>(expr.get());
        EXPECT_EQ(binOp->getOperator(), testCase.second)
            << "Wrong operator for: " << testCase.first;
    }
}

TEST_F(ComprehensiveParserTest, ParseUnaryOperators) {
    std::vector<std::pair<std::string, std::string>> testCases = {
        {"-5", "-"}, {"!true", "!"}, {"not false", "not"}, {"+42", "+"}};

    for (const auto& testCase : testCases) {
        auto program = parseString(testCase.first);

        ASSERT_NE(program, nullptr) << "Failed to parse: " << testCase.first;
        EXPECT_EQ(program->getStatements().size(), 1);

        auto* stmt = program->getStatements()[0].get();
        auto* exprStmt = static_cast<ExpressionStatement*>(stmt);
        const auto& expr = exprStmt->getExpression();
        EXPECT_EQ(expr->getTypeName(), "UnaryOperation");

        auto* unaryOp = static_cast<const UnaryOperation*>(expr.get());
        EXPECT_EQ(unaryOp->getOperator(), testCase.second)
            << "Wrong operator for: " << testCase.first;
    }
}

TEST_F(ComprehensiveParserTest, ParseAssignmentOperators) {
    std::vector<std::pair<std::string, std::string>> testCases = {
        {"x = 5", "="}, {"x += 5", "+="}, {"x -= 5", "-="}, {"x *= 5", "*="}, {"x /= 5", "/="}, {"x %= 5", "%="}, {"x ^= 5", "^="}};

    for (const auto& testCase : testCases) {
        auto program = parseString(testCase.first);

        ASSERT_NE(program, nullptr) << "Failed to parse: " << testCase.first;
        EXPECT_EQ(program->getStatements().size(), 1);

        auto* stmt = program->getStatements()[0].get();
        EXPECT_EQ(stmt->getTypeName(), "Assignment");

        auto* assignment = static_cast<const Assignment*>(stmt);
        EXPECT_EQ(assignment->getVariableName(), "x");
        EXPECT_EQ(assignment->getOperator(), testCase.second)
            << "Wrong operator for: " << testCase.first;
    }
}

TEST_F(ComprehensiveParserTest, ParseIfStatement) {
    auto program = parseString("if true then x = 1 end if");

    ASSERT_NE(program, nullptr);
    EXPECT_EQ(program->getStatements().size(), 1);

    auto* stmt = program->getStatements()[0].get();
    EXPECT_EQ(stmt->getTypeName(), "IfStatement");

    auto* ifStmt = static_cast<const IfStatement*>(stmt);
    EXPECT_EQ(ifStmt->getCondition()->getTypeName(), "BooleanLiteral");
    EXPECT_EQ(ifStmt->getThenBody().size(), 1);
    EXPECT_EQ(ifStmt->getElseBody().size(), 0);
}

TEST_F(ComprehensiveParserTest, ParseIfElseStatement) {
    auto program = parseString("if true then x = 1 else x = 2 end if");

    ASSERT_NE(program, nullptr);
    EXPECT_EQ(program->getStatements().size(), 1);

    auto* stmt = program->getStatements()[0].get();
    EXPECT_EQ(stmt->getTypeName(), "IfStatement");

    auto* ifStmt = static_cast<const IfStatement*>(stmt);
    EXPECT_EQ(ifStmt->getCondition()->getTypeName(), "BooleanLiteral");
    EXPECT_EQ(ifStmt->getThenBody().size(), 1);
    EXPECT_EQ(ifStmt->getElseBody().size(), 1);
}

TEST_F(ComprehensiveParserTest, ParseFunctionDefinition) {
    auto program = parseString("function(x, y) return x + y end function");

    ASSERT_NE(program, nullptr);
    EXPECT_EQ(program->getStatements().size(), 1);

    auto* stmt = program->getStatements()[0].get();
    EXPECT_EQ(stmt->getTypeName(), "ExpressionStatement");

    auto* exprStmt = static_cast<ExpressionStatement*>(stmt);
    const auto& expr = exprStmt->getExpression();
    EXPECT_EQ(expr->getTypeName(), "FunctionDefinition");

    auto* funcDef = static_cast<const FunctionDefinition*>(expr.get());
    EXPECT_EQ(funcDef->getParameters().size(), 2);
    EXPECT_EQ(funcDef->getParameters()[0], "x");
    EXPECT_EQ(funcDef->getParameters()[1], "y");
    EXPECT_EQ(funcDef->getBody().size(), 1);
}

TEST_F(ComprehensiveParserTest, ParseFunctionCall) {
    auto program = parseString("print(\"hello\", 42)");

    ASSERT_NE(program, nullptr);
    EXPECT_EQ(program->getStatements().size(), 1);

    auto* stmt = program->getStatements()[0].get();
    auto* exprStmt = static_cast<ExpressionStatement*>(stmt);
    const auto& expr = exprStmt->getExpression();
    EXPECT_EQ(expr->getTypeName(), "FunctionCall");

    auto* funcCall = static_cast<const FunctionCall*>(expr.get());
    EXPECT_EQ(funcCall->getFunction()->getTypeName(), "Identifier");
    EXPECT_EQ(funcCall->getArguments().size(), 2);
}

TEST_F(ComprehensiveParserTest, ParseListLiteral) {
    auto program = parseString("[1, 2, 3, \"hello\", true]");

    ASSERT_NE(program, nullptr);
    EXPECT_EQ(program->getStatements().size(), 1);

    auto* stmt = program->getStatements()[0].get();
    auto* exprStmt = static_cast<ExpressionStatement*>(stmt);
    const auto& expr = exprStmt->getExpression();
    EXPECT_EQ(expr->getTypeName(), "ListLiteral");

    auto* listLit = static_cast<const ListLiteral*>(expr.get());
    EXPECT_EQ(listLit->getElements().size(), 5);

    EXPECT_EQ(listLit->getElements()[0]->getTypeName(), "NumberLiteral");
    EXPECT_EQ(listLit->getElements()[1]->getTypeName(), "NumberLiteral");
    EXPECT_EQ(listLit->getElements()[2]->getTypeName(), "NumberLiteral");
    EXPECT_EQ(listLit->getElements()[3]->getTypeName(), "StringLiteral");
    EXPECT_EQ(listLit->getElements()[4]->getTypeName(), "BooleanLiteral");
}

TEST_F(ComprehensiveParserTest, ParseIndexAccess) {
    auto program = parseString("arr[0]");

    ASSERT_NE(program, nullptr);
    EXPECT_EQ(program->getStatements().size(), 1);

    auto* stmt = program->getStatements()[0].get();
    auto* exprStmt = static_cast<ExpressionStatement*>(stmt);
    const auto& expr = exprStmt->getExpression();
    EXPECT_EQ(expr->getTypeName(), "IndexAccess");

    auto* indexAccess = static_cast<const IndexAccess*>(expr.get());
    EXPECT_EQ(indexAccess->getObject()->getTypeName(), "Identifier");
    EXPECT_EQ(indexAccess->getIndex()->getTypeName(), "NumberLiteral");
    EXPECT_EQ(indexAccess->getEndIndex(), nullptr);
}

TEST_F(ComprehensiveParserTest, ParseSliceAccess) {
    auto program = parseString("arr[1:3]");

    ASSERT_NE(program, nullptr);
    EXPECT_EQ(program->getStatements().size(), 1);

    auto* stmt = program->getStatements()[0].get();
    auto* exprStmt = static_cast<ExpressionStatement*>(stmt);
    const auto& expr = exprStmt->getExpression();
    EXPECT_EQ(expr->getTypeName(), "IndexAccess");

    auto* indexAccess = static_cast<const IndexAccess*>(expr.get());
    EXPECT_EQ(indexAccess->getObject()->getTypeName(), "Identifier");
    EXPECT_EQ(indexAccess->getIndex()->getTypeName(), "NumberLiteral");
    EXPECT_NE(indexAccess->getEndIndex(), nullptr);
    EXPECT_EQ(indexAccess->getEndIndex()->getTypeName(), "NumberLiteral");
}

TEST_F(ComprehensiveParserTest, ParseComplexExpression) {
    auto program = parseString("(a + b) * func(x, y) - arr[i]");

    ASSERT_NE(program, nullptr);
    EXPECT_EQ(program->getStatements().size(), 1);

    auto* stmt = program->getStatements()[0].get();
    auto* exprStmt = static_cast<ExpressionStatement*>(stmt);
    const auto& expr = exprStmt->getExpression();
    EXPECT_EQ(expr->getTypeName(), "BinaryOperation");
}

TEST_F(ComprehensiveParserTest, ParseNestedFunctionCalls) {
    auto program = parseString("print(add(1, 2), multiply(3, 4))");

    ASSERT_NE(program, nullptr);
    EXPECT_EQ(program->getStatements().size(), 1);

    auto* stmt = program->getStatements()[0].get();
    auto* exprStmt = static_cast<ExpressionStatement*>(stmt);
    const auto& expr = exprStmt->getExpression();
    EXPECT_EQ(expr->getTypeName(), "FunctionCall");

    auto* funcCall = static_cast<const FunctionCall*>(expr.get());
    EXPECT_EQ(funcCall->getArguments().size(), 2);
    EXPECT_EQ(funcCall->getArguments()[0]->getTypeName(), "FunctionCall");
    EXPECT_EQ(funcCall->getArguments()[1]->getTypeName(), "FunctionCall");
}

TEST_F(ComprehensiveParserTest, ParseErrorRecovery) {
    auto program = parseString("if true then x = else y = 2 end if");

    EXPECT_NE(program, nullptr);
}

TEST_F(ComprehensiveParserTest, ParseEmptyProgram) {
    auto program = parseString("");

    ASSERT_NE(program, nullptr);
    EXPECT_EQ(program->getStatements().size(), 0);
}

TEST_F(ComprehensiveParserTest, ParseMultipleStatements) {
    auto program = parseString(R"(
        x = 5
        y = 10
        if x < y then
            print("x is smaller")
        else
            print("y is smaller")
        end if
        for i in [1, 2, 3]
            print(i)
        end for
    )");

    ASSERT_NE(program, nullptr);
    EXPECT_GE(program->getStatements().size(), 4);
}