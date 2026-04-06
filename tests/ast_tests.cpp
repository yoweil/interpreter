#include <gtest/gtest.h>

#include <memory>
#include <sstream>
#include <vector>

#include "../src/ast/ast.hpp"

class ASTTest : public ::testing::Test {
   protected:
    void SetUp() override {}
};

TEST_F(ASTTest, NumberLiteralCreation) {
    auto numberLit = std::make_unique<NumberLiteral>(42.0);

    EXPECT_EQ(numberLit->getValue(), 42.0);
    EXPECT_EQ(numberLit->getTypeName(), "NumberLiteral");
}

TEST_F(ASTTest, StringLiteralCreation) {
    auto stringLit = std::make_unique<StringLiteral>("Hello, World!");

    EXPECT_EQ(stringLit->getValue(), "Hello, World!");
    EXPECT_EQ(stringLit->getTypeName(), "StringLiteral");
}

TEST_F(ASTTest, BooleanLiteralCreation) {
    auto trueLit = std::make_unique<BooleanLiteral>(true);
    auto falseLit = std::make_unique<BooleanLiteral>(false);

    EXPECT_TRUE(trueLit->getValue());
    EXPECT_FALSE(falseLit->getValue());
    EXPECT_EQ(trueLit->getTypeName(), "BooleanLiteral");
    EXPECT_EQ(falseLit->getTypeName(), "BooleanLiteral");
}

TEST_F(ASTTest, NilLiteralCreation) {
    auto nilLit = std::make_unique<NilLiteral>();

    EXPECT_EQ(nilLit->getTypeName(), "NilLiteral");
}

TEST_F(ASTTest, IdentifierCreation) {
    auto identifier = std::make_unique<Identifier>("myVariable");

    EXPECT_EQ(identifier->getName(), "myVariable");
    EXPECT_EQ(identifier->getTypeName(), "Identifier");
}

TEST_F(ASTTest, BinaryOperationCreation) {
    auto left = std::make_unique<NumberLiteral>(5.0);
    auto right = std::make_unique<NumberLiteral>(3.0);

    auto binOp = std::make_unique<BinaryOperation>(std::move(left), "+",
                                                   std::move(right));

    EXPECT_EQ(binOp->getOperator(), "+");
    EXPECT_EQ(binOp->getTypeName(), "BinaryOperation");
    ASSERT_NE(binOp->getLeft(), nullptr);
    ASSERT_NE(binOp->getRight(), nullptr);
    EXPECT_EQ(binOp->getLeft()->getTypeName(), "NumberLiteral");
    EXPECT_EQ(binOp->getRight()->getTypeName(), "NumberLiteral");
}

TEST_F(ASTTest, BinaryOperationArithmetic) {
    auto left = std::make_unique<NumberLiteral>(10.0);
    auto right = std::make_unique<NumberLiteral>(2.0);

    std::vector<std::string> operators = {"+", "-", "*", "/", "%", "^"};

    for (const auto& op : operators) {
        auto leftCopy = std::make_unique<NumberLiteral>(10.0);
        auto rightCopy = std::make_unique<NumberLiteral>(2.0);

        auto binOp = std::make_unique<BinaryOperation>(std::move(leftCopy), op,
                                                       std::move(rightCopy));

        EXPECT_EQ(binOp->getOperator(), op);
        EXPECT_EQ(binOp->getTypeName(), "BinaryOperation");
    }
}

TEST_F(ASTTest, BinaryOperationComparison) {
    auto left = std::make_unique<NumberLiteral>(5.0);
    auto right = std::make_unique<NumberLiteral>(3.0);

    std::vector<std::string> operators = {"==", "!=", "<", ">", "<=", ">="};

    for (const auto& op : operators) {
        auto leftCopy = std::make_unique<NumberLiteral>(5.0);
        auto rightCopy = std::make_unique<NumberLiteral>(3.0);

        auto binOp = std::make_unique<BinaryOperation>(std::move(leftCopy), op,
                                                       std::move(rightCopy));

        EXPECT_EQ(binOp->getOperator(), op);
        EXPECT_EQ(binOp->getTypeName(), "BinaryOperation");
    }
}

TEST_F(ASTTest, BinaryOperationLogical) {
    auto left = std::make_unique<BooleanLiteral>(true);
    auto right = std::make_unique<BooleanLiteral>(false);

    std::vector<std::string> operators = {"and", "or"};

    for (const auto& op : operators) {
        auto leftCopy = std::make_unique<BooleanLiteral>(true);
        auto rightCopy = std::make_unique<BooleanLiteral>(false);

        auto binOp = std::make_unique<BinaryOperation>(std::move(leftCopy), op,
                                                       std::move(rightCopy));

        EXPECT_EQ(binOp->getOperator(), op);
        EXPECT_EQ(binOp->getTypeName(), "BinaryOperation");
    }
}

TEST_F(ASTTest, UnaryOperationCreation) {
    auto operand = std::make_unique<NumberLiteral>(5.0);

    auto unaryOp = std::make_unique<UnaryOperation>("-", std::move(operand));

    EXPECT_EQ(unaryOp->getOperator(), "-");
    EXPECT_EQ(unaryOp->getTypeName(), "UnaryOperation");
    ASSERT_NE(unaryOp->getOperand(), nullptr);
    EXPECT_EQ(unaryOp->getOperand()->getTypeName(), "NumberLiteral");
}

TEST_F(ASTTest, UnaryOperationTypes) {
    std::vector<std::string> operators = {"-", "!", "not"};

    for (const auto& op : operators) {
        auto operand = std::make_unique<NumberLiteral>(5.0);
        auto unaryOp = std::make_unique<UnaryOperation>(op, std::move(operand));

        EXPECT_EQ(unaryOp->getOperator(), op);
        EXPECT_EQ(unaryOp->getTypeName(), "UnaryOperation");
    }
}

TEST_F(ASTTest, ListLiteralEmpty) {
    std::vector<std::unique_ptr<Expression>> elements;
    auto listLit = std::make_unique<ListLiteral>(std::move(elements));

    EXPECT_EQ(listLit->getElements().size(), 0);
    EXPECT_EQ(listLit->getTypeName(), "ListLiteral");
}

TEST_F(ASTTest, ListLiteralWithElements) {
    std::vector<std::unique_ptr<Expression>> elements;
    elements.push_back(std::make_unique<NumberLiteral>(1.0));
    elements.push_back(std::make_unique<NumberLiteral>(2.0));
    elements.push_back(std::make_unique<NumberLiteral>(3.0));

    auto listLit = std::make_unique<ListLiteral>(std::move(elements));

    EXPECT_EQ(listLit->getElements().size(), 3);
    EXPECT_EQ(listLit->getTypeName(), "ListLiteral");
}

TEST_F(ASTTest, ListLiteralMixedTypes) {
    std::vector<std::unique_ptr<Expression>> elements;
    elements.push_back(std::make_unique<NumberLiteral>(42.0));
    elements.push_back(std::make_unique<StringLiteral>("hello"));
    elements.push_back(std::make_unique<BooleanLiteral>(true));
    elements.push_back(std::make_unique<NilLiteral>());

    auto listLit = std::make_unique<ListLiteral>(std::move(elements));

    EXPECT_EQ(listLit->getElements().size(), 4);
    EXPECT_EQ(listLit->getTypeName(), "ListLiteral");
}

TEST_F(ASTTest, IndexAccessSimple) {
    auto list = std::make_unique<Identifier>("myList");
    auto index = std::make_unique<NumberLiteral>(0.0);

    auto indexAccess = std::make_unique<IndexAccess>(std::move(list),
                                                     std::move(index), nullptr);

    EXPECT_EQ(indexAccess->getTypeName(), "IndexAccess");
    ASSERT_NE(indexAccess->getObject(), nullptr);
    ASSERT_NE(indexAccess->getIndex(), nullptr);
    EXPECT_EQ(indexAccess->getEndIndex(), nullptr);
}

TEST_F(ASTTest, IndexAccessSlice) {
    auto list = std::make_unique<Identifier>("myList");
    auto startIndex = std::make_unique<NumberLiteral>(1.0);
    auto endIndex = std::make_unique<NumberLiteral>(5.0);

    auto indexAccess = std::make_unique<IndexAccess>(
        std::move(list), std::move(startIndex), std::move(endIndex));

    EXPECT_EQ(indexAccess->getTypeName(), "IndexAccess");
    ASSERT_NE(indexAccess->getObject(), nullptr);
    ASSERT_NE(indexAccess->getIndex(), nullptr);
    ASSERT_NE(indexAccess->getEndIndex(), nullptr);
}

TEST_F(ASTTest, FunctionCallNoArguments) {
    auto function = std::make_unique<Identifier>("myFunction");
    std::vector<std::unique_ptr<Expression>> arguments;

    auto funcCall = std::make_unique<FunctionCall>(std::move(function),
                                                   std::move(arguments));

    EXPECT_EQ(funcCall->getTypeName(), "FunctionCall");
    ASSERT_NE(funcCall->getFunction(), nullptr);
    EXPECT_EQ(funcCall->getArguments().size(), 0);
}

TEST_F(ASTTest, FunctionCallWithArguments) {
    auto function = std::make_unique<Identifier>("print");
    std::vector<std::unique_ptr<Expression>> arguments;
    arguments.push_back(std::make_unique<StringLiteral>("Hello"));
    arguments.push_back(std::make_unique<NumberLiteral>(42.0));

    auto funcCall = std::make_unique<FunctionCall>(std::move(function),
                                                   std::move(arguments));

    EXPECT_EQ(funcCall->getTypeName(), "FunctionCall");
    ASSERT_NE(funcCall->getFunction(), nullptr);
    EXPECT_EQ(funcCall->getArguments().size(), 2);
}

TEST_F(ASTTest, FunctionDefinitionEmpty) {
    std::vector<std::string> parameters;
    std::vector<std::unique_ptr<Statement>> body;

    auto funcDef = std::make_unique<FunctionDefinition>(std::move(parameters),
                                                        std::move(body));

    EXPECT_EQ(funcDef->getTypeName(), "FunctionDefinition");
    EXPECT_EQ(funcDef->getParameters().size(), 0);
    EXPECT_EQ(funcDef->getBody().size(), 0);
}

TEST_F(ASTTest, FunctionDefinitionWithParameters) {
    std::vector<std::string> parameters = {"x", "y", "z"};
    std::vector<std::unique_ptr<Statement>> body;

    auto returnValue = std::make_unique<NumberLiteral>(42.0);
    auto returnStmt = std::make_unique<ReturnStatement>(std::move(returnValue));
    body.push_back(std::move(returnStmt));

    auto funcDef = std::make_unique<FunctionDefinition>(std::move(parameters),
                                                        std::move(body));

    EXPECT_EQ(funcDef->getTypeName(), "FunctionDefinition");
    EXPECT_EQ(funcDef->getParameters().size(), 3);
    EXPECT_EQ(funcDef->getBody().size(), 1);
}

TEST_F(ASTTest, AssignmentStatement) {
    auto value = std::make_unique<NumberLiteral>(42.0);
    auto assignment = std::make_unique<Assignment>("x", "=", std::move(value));

    EXPECT_EQ(assignment->getTypeName(), "Assignment");
    EXPECT_EQ(assignment->getVariableName(), "x");
    EXPECT_EQ(assignment->getOperator(), "=");
    ASSERT_NE(assignment->getValue(), nullptr);
}

TEST_F(ASTTest, ExpressionStatement) {
    auto expr = std::make_unique<NumberLiteral>(42.0);
    auto exprStmt = std::make_unique<ExpressionStatement>(std::move(expr));

    EXPECT_EQ(exprStmt->getTypeName(), "ExpressionStatement");
    ASSERT_NE(exprStmt->getExpression(), nullptr);
}

TEST_F(ASTTest, ReturnStatementWithValue) {
    auto value = std::make_unique<StringLiteral>("result");
    auto returnStmt = std::make_unique<ReturnStatement>(std::move(value));

    EXPECT_EQ(returnStmt->getTypeName(), "ReturnStatement");
    ASSERT_NE(returnStmt->getValue(), nullptr);
}

TEST_F(ASTTest, ReturnStatementWithoutValue) {
    auto returnStmt = std::make_unique<ReturnStatement>(nullptr);

    EXPECT_EQ(returnStmt->getTypeName(), "ReturnStatement");
    EXPECT_EQ(returnStmt->getValue(), nullptr);
}

TEST_F(ASTTest, BreakStatement) {
    auto breakStmt = std::make_unique<BreakStatement>();

    EXPECT_EQ(breakStmt->getTypeName(), "BreakStatement");
}

TEST_F(ASTTest, ContinueStatement) {
    auto continueStmt = std::make_unique<ContinueStatement>();

    EXPECT_EQ(continueStmt->getTypeName(), "ContinueStatement");
}

TEST_F(ASTTest, IfStatementSimple) {
    auto condition = std::make_unique<BooleanLiteral>(true);
    std::vector<std::unique_ptr<Statement>> thenBody;
    std::vector<std::unique_ptr<Statement>> elseBody;

    auto returnStmt =
        std::make_unique<ReturnStatement>(std::make_unique<NumberLiteral>(1.0));
    thenBody.push_back(std::move(returnStmt));

    auto ifStmt = std::make_unique<IfStatement>(
        std::move(condition), std::move(thenBody), std::move(elseBody));

    EXPECT_EQ(ifStmt->getTypeName(), "IfStatement");
    ASSERT_NE(ifStmt->getCondition(), nullptr);
    EXPECT_EQ(ifStmt->getThenBody().size(), 1);
    EXPECT_EQ(ifStmt->getElseBody().size(), 0);
}

TEST_F(ASTTest, WhileStatement) {
    auto condition = std::make_unique<BooleanLiteral>(true);
    std::vector<std::unique_ptr<Statement>> body;

    auto breakStmt = std::make_unique<BreakStatement>();
    body.push_back(std::move(breakStmt));

    auto whileStmt =
        std::make_unique<WhileStatement>(std::move(condition), std::move(body));

    EXPECT_EQ(whileStmt->getTypeName(), "WhileStatement");
    ASSERT_NE(whileStmt->getCondition(), nullptr);
    EXPECT_EQ(whileStmt->getBody().size(), 1);
}

TEST_F(ASTTest, ForStatement) {
    auto iterable = std::make_unique<Identifier>("myList");
    std::vector<std::unique_ptr<Statement>> body;

    auto continueStmt = std::make_unique<ContinueStatement>();
    body.push_back(std::move(continueStmt));

    auto forStmt = std::make_unique<ForStatement>("item", std::move(iterable),
                                                  std::move(body));

    EXPECT_EQ(forStmt->getTypeName(), "ForStatement");
    EXPECT_EQ(forStmt->getIteratorName(), "item");
    ASSERT_NE(forStmt->getIterable(), nullptr);
    EXPECT_EQ(forStmt->getBody().size(), 1);
}

TEST_F(ASTTest, ProgramEmpty) {
    std::vector<std::unique_ptr<Statement>> statements;
    auto program = std::make_unique<Program>(std::move(statements));

    EXPECT_EQ(program->getTypeName(), "Program");
    EXPECT_EQ(program->getStatements().size(), 0);
}

TEST_F(ASTTest, ProgramWithStatements) {
    std::vector<std::unique_ptr<Statement>> statements;

    auto assignment = std::make_unique<Assignment>(
        "x", "=", std::make_unique<NumberLiteral>(42.0));
    statements.push_back(std::move(assignment));

    auto returnStmt =
        std::make_unique<ReturnStatement>(std::make_unique<Identifier>("x"));
    statements.push_back(std::move(returnStmt));

    auto program = std::make_unique<Program>(std::move(statements));

    EXPECT_EQ(program->getTypeName(), "Program");
    EXPECT_EQ(program->getStatements().size(), 2);
}

TEST_F(ASTTest, ComplexExpression) {
    auto left = std::make_unique<NumberLiteral>(5.0);
    auto right = std::make_unique<NumberLiteral>(3.0);
    auto addition = std::make_unique<BinaryOperation>(std::move(left), "+",
                                                      std::move(right));

    auto multiplier = std::make_unique<NumberLiteral>(2.0);
    auto multiplication = std::make_unique<BinaryOperation>(
        std::move(addition), "*", std::move(multiplier));

    EXPECT_EQ(multiplication->getTypeName(), "BinaryOperation");
    EXPECT_EQ(multiplication->getOperator(), "*");
    ASSERT_NE(multiplication->getLeft(), nullptr);
    ASSERT_NE(multiplication->getRight(), nullptr);
    EXPECT_EQ(multiplication->getLeft()->getTypeName(), "BinaryOperation");
    EXPECT_EQ(multiplication->getRight()->getTypeName(), "NumberLiteral");
}

TEST_F(ASTTest, NestedFunctionCall) {
    std::vector<std::unique_ptr<Expression>> innerArgs;
    innerArgs.push_back(std::make_unique<NumberLiteral>(1.0));
    innerArgs.push_back(std::make_unique<NumberLiteral>(2.0));

    auto innerCall = std::make_unique<FunctionCall>(
        std::make_unique<Identifier>("add"), std::move(innerArgs));

    std::vector<std::unique_ptr<Expression>> outerArgs;
    outerArgs.push_back(std::move(innerCall));

    auto outerCall = std::make_unique<FunctionCall>(
        std::make_unique<Identifier>("print"), std::move(outerArgs));

    EXPECT_EQ(outerCall->getTypeName(), "FunctionCall");
    EXPECT_EQ(outerCall->getArguments().size(), 1);
    EXPECT_EQ(outerCall->getArguments()[0]->getTypeName(), "FunctionCall");
}

TEST_F(ASTTest, MoveSemantics) {
    auto original = std::make_unique<NumberLiteral>(42.0);
    auto moved = std::move(original);

    EXPECT_EQ(original, nullptr);
    ASSERT_NE(moved, nullptr);
    EXPECT_EQ(moved->getValue(), 42.0);
}

TEST_F(ASTTest, NodeTypeConsistency) {
    std::vector<std::unique_ptr<ASTNode>> nodes;

    nodes.push_back(std::make_unique<NumberLiteral>(1.0));
    nodes.push_back(std::make_unique<StringLiteral>("test"));
    nodes.push_back(std::make_unique<BooleanLiteral>(true));
    nodes.push_back(std::make_unique<NilLiteral>());
    nodes.push_back(std::make_unique<Identifier>("var"));

    std::vector<std::string> expectedTypes = {"NumberLiteral", "StringLiteral",
                                              "BooleanLiteral", "NilLiteral",
                                              "Identifier"};

    for (size_t i = 0; i < nodes.size(); ++i) {
        EXPECT_EQ(nodes[i]->getTypeName(), expectedTypes[i])
            << "Node " << i << " has incorrect type";
    }
}