#pragma once

#include "../types/types.hpp"
#include <memory>
#include <vector>
#include <string>
#include <iostream>
#include <concepts>
#include <variant>
#include <functional>
#include <unordered_map>
#include <algorithm>

template<typename> class ASTVisitor;
class ScriptInterpreter;
class ASTNode;

template<typename T>
concept ASTNodeType = std::derived_from<T, ASTNode>;

template<typename Derived>
class ASTNodeBase {
public:
    virtual ~ASTNodeBase() = default;

    std::unique_ptr<ASTNode> clone() const {
        return std::make_unique<Derived>(static_cast<const Derived&>(*this));
    }

    template<ASTNodeType T>
    const T* as() const {
        return dynamic_cast<const T*>(this);
    }

    template<ASTNodeType T>
    T* as() {
        return dynamic_cast<T*>(this);
    }

    template<ASTNodeType T>
    bool is() const {
        return dynamic_cast<const T*>(this) != nullptr;
    }

protected:
    std::string getIndent(int level) const {
        return std::string(level * 2, ' ');
    }
};

template<typename ReturnType>
class ASTVisitor;

class ASTNode : public ASTNodeBase<ASTNode> {
public:
    virtual ~ASTNode() = default;
    virtual std::string toString() const = 0;
    virtual std::string getTypeName() const = 0;
    virtual void print(std::ostream& os, int indent = 0) const = 0;
    virtual std::unique_ptr<ASTNode> clone() const = 0;

    virtual bool isExpression() const { return false; }
    virtual bool isStatement() const { return false; }
    virtual bool isLiteral() const { return false; }

    template<ASTNodeType T>
    std::unique_ptr<T> safe_clone_cast(const std::unique_ptr<ASTNode>& node) const {
        if (!node) return nullptr;
        auto cloned = node->clone();
        if (auto* ptr = dynamic_cast<T*>(cloned.release())) {
            return std::unique_ptr<T>(ptr);
        }
        throw std::runtime_error("Invalid cast in clone operation");
    }

    template<ASTNodeType T, typename U>
    std::unique_ptr<T> safe_clone_cast(const std::unique_ptr<U>& node) const {
        if (!node) return nullptr;
        auto cloned = node->clone();
        if (auto* ptr = dynamic_cast<T*>(cloned.release())) {
            return std::unique_ptr<T>(ptr);
        }
        throw std::runtime_error("Invalid cast in clone operation");
    }
};

template<typename ReturnType>
class ASTVisitor {
private:
    using VisitorFunction = std::function<ReturnType(const ASTNode&)>;
    std::unordered_map<std::string, VisitorFunction> handlers;

public:
    template<ASTNodeType NodeType, typename Handler>
    void registerHandler(Handler&& handler) {
        static_assert(std::is_invocable_r_v<ReturnType, Handler, const NodeType&>,
                     "Handler must be callable with NodeType and return ReturnType");
        
        handlers[NodeType{}.getTypeName()] = 
            [handler = std::forward<Handler>(handler)](const ASTNode& node) -> ReturnType {
                if (const auto* specific = dynamic_cast<const NodeType*>(&node)) {
                    if constexpr (std::is_void_v<ReturnType>) {
                        handler(*specific);
                    } else {
                        return handler(*specific);
                    }
                } else {
                    throw std::runtime_error("Invalid node type cast");
                }
            };
    }

    template<typename... HandlerPairs>
    void registerHandlers(HandlerPairs&&... pairs) {
        (registerHandlerPair(std::forward<HandlerPairs>(pairs)), ...);
    }

    auto visit(const ASTNode& node) -> std::conditional_t<std::is_void_v<ReturnType>, void, ReturnType> {
        auto it = handlers.find(node.getTypeName());
        if (it != handlers.end()) {
            if constexpr (std::is_void_v<ReturnType>) {
                it->second(node);
            } else {
                return it->second(node);
            }
        } else {
            throw std::runtime_error("No handler for node type: " + node.getTypeName());
        }
    }

private:
    template<typename HandlerPair>
    void registerHandlerPair(HandlerPair&& pair) {
        registerHandler<typename HandlerPair::first_type>(pair.second);
    }
};

class Expression : public ASTNode {
public:
    bool isExpression() const override { return true; }
    
    virtual bool isConstant() const { return false; }
    virtual bool hasVariable(const std::string&) const { return false; }
    
    template<typename InterpreterType>
    auto evaluate(InterpreterType& interpreter) 
        -> std::enable_if_t<requires { interpreter.evaluate(*this); }, Value> {
        return interpreter.evaluate(*this);
    }
};

class Statement : public ASTNode {
public:
    bool isStatement() const override { return true; }
    
    template<typename InterpreterType>
    auto execute(InterpreterType& interpreter)
        -> std::enable_if_t<requires { interpreter.execute(*this); }, void> {
        interpreter.execute(*this);
    }
};

template<typename T>
concept ExpressionType = std::derived_from<T, Expression>;

template<typename T>
concept StatementType = std::derived_from<T, Statement>;

class Program : public ASTNode {
private:
    std::vector<std::unique_ptr<Statement>> statements;
public:
    explicit Program(std::vector<std::unique_ptr<Statement>> stmts)
        : statements(std::move(stmts)) {}

    std::string getTypeName() const override { return "Program"; }
    std::string toString() const override { return "<Program>"; }
    void print(std::ostream& os, int indent = 0) const override {
        os << getIndent(indent) << "Program:" << std::endl;
        for (const auto& s : statements) {
            s->print(os, indent + 1);
        }
    }
    std::unique_ptr<ASTNode> clone() const override {
        std::vector<std::unique_ptr<Statement>> cloned;
        for (const auto& s : statements) {
            cloned.push_back(safe_clone_cast<Statement>(s));
        }
        return std::make_unique<Program>(std::move(cloned));
    }

    const std::vector<std::unique_ptr<Statement>>& getStatements() const { return statements; }
};

template<typename ValueType>
class LiteralBase : public Expression {
private:
    ValueType value;

public:
    template<typename... Args>
    explicit LiteralBase(Args&&... args) 
        requires std::constructible_from<ValueType, Args...>
        : value(std::forward<Args>(args)...) {}

    const ValueType& getValue() const { return value; }
    void setValue(const ValueType& val) { value = val; }
    
    bool isLiteral() const override { return true; }
    bool isConstant() const override { return true; }
    
    std::string toString() const override {
        if constexpr (StringLike<ValueType>) {
            return "\"" + std::string(value) + "\"";
        } else if constexpr (Numeric<ValueType>) {
            return std::to_string(value);
        } else if constexpr (std::is_same_v<ValueType, bool>) {
            return value ? "true" : "false";
        } else {
            return "literal";
        }
    }
};

class NumberLiteral : public LiteralBase<double> {
public:
    explicit NumberLiteral(double val) : LiteralBase<double>(val) {}
    
    std::string getTypeName() const override { return "NumberLiteral"; }
    
    void print(std::ostream& os, int indent = 0) const override {
        os << getIndent(indent) << "NumberLiteral: " << getValue() << std::endl;
    }
    
    std::unique_ptr<ASTNode> clone() const override {
        return std::make_unique<NumberLiteral>(getValue());
    }
};

class StringLiteral : public LiteralBase<std::string> {
public:
    explicit StringLiteral(std::string val) : LiteralBase<std::string>(std::move(val)) {}
    
    std::string getTypeName() const override { return "StringLiteral"; }
    
    void print(std::ostream& os, int indent = 0) const override {
        os << getIndent(indent) << "StringLiteral: \"" << getValue() << "\"" << std::endl;
    }
    
    std::unique_ptr<ASTNode> clone() const override {
        return std::make_unique<StringLiteral>(getValue());
    }
};

class BooleanLiteral : public LiteralBase<bool> {
public:
    explicit BooleanLiteral(bool val) : LiteralBase<bool>(val) {}
    
    std::string getTypeName() const override { return "BooleanLiteral"; }
    
    void print(std::ostream& os, int indent = 0) const override {
        os << getIndent(indent) << "BooleanLiteral: " << (getValue() ? "true" : "false") << std::endl;
    }
    
    std::unique_ptr<ASTNode> clone() const override {
        return std::make_unique<BooleanLiteral>(getValue());
    }
};

class NilLiteral : public Expression {
public:
    std::string getTypeName() const override { return "NilLiteral"; }
    std::string toString() const override { return "nil"; }
    bool isLiteral() const override { return true; }
    bool isConstant() const override { return true; }
    
    void print(std::ostream& os, int indent = 0) const override {
        os << getIndent(indent) << "NilLiteral" << std::endl;
    }
    
    std::unique_ptr<ASTNode> clone() const override {
        return std::make_unique<NilLiteral>();
    }
};

class ListLiteral : public Expression {
private:
    std::vector<std::unique_ptr<Expression>> elements;

public:
    template<ExpressionType... Exprs>
    explicit ListLiteral(std::unique_ptr<Exprs>... exprs) {
        elements.reserve(sizeof...(exprs));
        (elements.push_back(std::move(exprs)), ...);
    }
    
    explicit ListLiteral(std::vector<std::unique_ptr<Expression>> elems)
        : elements(std::move(elems)) {}

    std::string getTypeName() const override { return "ListLiteral"; }
    bool isLiteral() const override { return true; }
    
    bool isConstant() const override {
        return std::all_of(elements.begin(), elements.end(),
                          [](const auto& elem) { return elem->isConstant(); });
    }

    std::string toString() const override {
        std::string result = "[";
        for (size_t i = 0; i < elements.size(); ++i) {
            if (i > 0) result += ", ";
            result += elements[i]->toString();
        }
        result += "]";
        return result;
    }

    void print(std::ostream& os, int indent = 0) const override {
        os << getIndent(indent) << "ListLiteral:" << std::endl;
        for (const auto& elem : elements) {
            elem->print(os, indent + 1);
        }
    }

    std::unique_ptr<ASTNode> clone() const override {
        std::vector<std::unique_ptr<Expression>> clonedElements;
        for (const auto& elem : elements) {
            clonedElements.push_back(safe_clone_cast<Expression>(elem));
        }
        return std::make_unique<ListLiteral>(std::move(clonedElements));
    }

    const std::vector<std::unique_ptr<Expression>>& getElements() const { return elements; }
};

class Identifier : public Expression {
private:
    std::string name;

public:
    explicit Identifier(std::string n) : name(std::move(n)) {}

    std::string getTypeName() const override { return "Identifier"; }
    std::string toString() const override { return name; }
    
    bool hasVariable(const std::string& varName) const override {
        return name == varName;
    }

    void print(std::ostream& os, int indent = 0) const override {
        os << getIndent(indent) << "Identifier: " << name << std::endl;
    }

    std::unique_ptr<ASTNode> clone() const override {
        return std::make_unique<Identifier>(name);
    }

    const std::string& getName() const { return name; }
};

class BinaryOperation : public Expression {
private:
    std::unique_ptr<Expression> left;
    std::unique_ptr<Expression> right;
    std::string op;

public:
    template<ExpressionType L, ExpressionType R>
    BinaryOperation(std::unique_ptr<L> l, std::string operator_symbol, std::unique_ptr<R> r)
        : left(std::move(l)), right(std::move(r)), op(std::move(operator_symbol)) {}

    std::string getTypeName() const override { return "BinaryOperation"; }
    
    std::string toString() const override {
        return "(" + left->toString() + " " + op + " " + right->toString() + ")";
    }

    bool hasVariable(const std::string& name) const override {
        return left->hasVariable(name) || right->hasVariable(name);
    }

    bool isConstant() const override {
        return left->isConstant() && right->isConstant();
    }

    void print(std::ostream& os, int indent = 0) const override {
        os << getIndent(indent) << "BinaryOperation: " << op << std::endl;
        left->print(os, indent + 1);
        right->print(os, indent + 1);
    }

    std::unique_ptr<ASTNode> clone() const override {
        return std::make_unique<BinaryOperation>(
            safe_clone_cast<Expression>(left), op, safe_clone_cast<Expression>(right));
    }

    const std::unique_ptr<Expression>& getLeft() const { return left; }
    const std::unique_ptr<Expression>& getRight() const { return right; }
    const std::string& getOperator() const { return op; }

    template<typename... OpTypes>
    bool isOperatorOneOf() const {
        return ((op == OpTypes{}) || ...);
    }
    BinaryOperation(std::unique_ptr<Expression> l, std::string operator_symbol, std::unique_ptr<Expression> r)
        : left(std::move(l)), right(std::move(r)), op(std::move(operator_symbol)) {}
};

class ExpressionStatement : public Statement {
private:
    std::unique_ptr<Expression> expression;
public:
    explicit ExpressionStatement(std::unique_ptr<Expression> expr) : expression(std::move(expr)) {}
    std::string getTypeName() const override { return "ExpressionStatement"; }
    std::string toString() const override { return expression ? expression->toString() : ""; }

    void print(std::ostream& os, int indent = 0) const override {
        os << getIndent(indent) << "ExpressionStatement:" << std::endl;
        if (expression) expression->print(os, indent + 1);
    }

    std::unique_ptr<ASTNode> clone() const override {
        return std::make_unique<ExpressionStatement>(safe_clone_cast<Expression>(expression));
    }
    const std::unique_ptr<Expression>& getExpression() const { return expression; }
};

class UnaryOperation : public Expression {
private:
    std::string op;
    std::unique_ptr<Expression> operand;
public:
    UnaryOperation(std::string operator_symbol, std::unique_ptr<Expression> opd)
        : op(std::move(operator_symbol)), operand(std::move(opd)) {}

    std::string getTypeName() const override { return "UnaryOperation"; }
    std::string toString() const override { return op + operand->toString(); }

    void print(std::ostream& os, int indent = 0) const override {
        os << getIndent(indent) << "UnaryOperation: " << op << std::endl;
        if (operand) operand->print(os, indent + 1);
    }

    std::unique_ptr<ASTNode> clone() const override {
        return std::make_unique<UnaryOperation>(op, safe_clone_cast<Expression>(operand));
    }
    const std::string& getOperator() const { return op; }
    const std::unique_ptr<Expression>& getOperand() const { return operand; }
};

class IndexAccess : public Expression {
private:
    std::unique_ptr<Expression> object;
    std::unique_ptr<Expression> index;
    std::unique_ptr<Expression> endIndex;
    bool isSlice = false;
public:
    IndexAccess(std::unique_ptr<Expression> obj, std::unique_ptr<Expression> idx,
                std::unique_ptr<Expression> endIdx = nullptr, bool slice = false)
        : object(std::move(obj)), index(std::move(idx)), endIndex(std::move(endIdx)), isSlice(slice) {}

    std::string getTypeName() const override { return "IndexAccess"; }
    std::string toString() const override {
        if (!isSlice) return object->toString() + "[" + index->toString() + "]";
        return object->toString() + "[" + index->toString() + ":" + (endIndex ? endIndex->toString() : "") + "]";
    }

    void print(std::ostream& os, int indent = 0) const override {
        os << getIndent(indent) << "IndexAccess:" << std::endl;
        if (object) object->print(os, indent + 1);
        if (index) index->print(os, indent + 1);
        if (endIndex) endIndex->print(os, indent + 1);
    }

    std::unique_ptr<ASTNode> clone() const override {
        return std::make_unique<IndexAccess>(safe_clone_cast<Expression>(object),
                                             safe_clone_cast<Expression>(index),
                                             safe_clone_cast<Expression>(endIndex), isSlice);
    }
    const std::unique_ptr<Expression>& getObject() const { return object; }
    const std::unique_ptr<Expression>& getIndex() const { return index; }
    const std::unique_ptr<Expression>& getEndIndex() const { return endIndex; }
    bool getIsSlice() const { return isSlice; }
};

class MemberAccess : public Expression {
private:
    std::unique_ptr<Expression> object;
    std::string fieldName;
public:
    MemberAccess(std::unique_ptr<Expression> obj, std::string field)
        : object(std::move(obj)), fieldName(std::move(field)) {}

    std::string getTypeName() const override { return "MemberAccess"; }
    std::string toString() const override { return object->toString() + "." + fieldName; }

    void print(std::ostream& os, int indent = 0) const override {
        os << getIndent(indent) << "MemberAccess: " << fieldName << std::endl;
        if (object) object->print(os, indent + 1);
    }

    std::unique_ptr<ASTNode> clone() const override {
        return std::make_unique<MemberAccess>(safe_clone_cast<Expression>(object), fieldName);
    }
    const std::unique_ptr<Expression>& getObject() const { return object; }
    const std::string& getFieldName() const { return fieldName; }
};


class FunctionDefinition : public Expression {
private:
    std::vector<std::string> parameters;
    std::vector<std::unique_ptr<Statement>> body;
public:
    FunctionDefinition(std::vector<std::string> params, std::vector<std::unique_ptr<Statement>> b)
        : parameters(std::move(params)), body(std::move(b)) {}

    std::string getTypeName() const override { return "FunctionDefinition"; }
    std::string toString() const override { return "function(...)"; }

    void print(std::ostream& os, int indent = 0) const override {
        os << getIndent(indent) << "FunctionDefinition: (";
        for (size_t i = 0; i < parameters.size(); ++i) {
            if (i) os << ", ";
            os << parameters[i];
        }
        os << ")" << std::endl;
        for (const auto& s : body) s->print(os, indent + 1);
    }

    std::unique_ptr<ASTNode> clone() const override {
        std::vector<std::unique_ptr<Statement>> clonedBody;
        for (const auto& s : body) {
            clonedBody.push_back(safe_clone_cast<Statement>(s));
        }
        return std::make_unique<FunctionDefinition>(parameters, std::move(clonedBody));
    }
    const std::vector<std::string>& getParameters() const { return parameters; }
    const std::vector<std::unique_ptr<Statement>>& getBody() const { return body; }
};

class ReturnStatement : public Statement {
private:
    std::unique_ptr<Expression> value;
public:
    explicit ReturnStatement(std::unique_ptr<Expression> val) : value(std::move(val)) {}

    std::string getTypeName() const override { return "ReturnStatement"; }
    std::string toString() const override { return "return"; }

    void print(std::ostream& os, int indent = 0) const override {
        os << getIndent(indent) << "ReturnStatement" << std::endl;
        if (value) value->print(os, indent + 1);
    }

    std::unique_ptr<ASTNode> clone() const override { 
        return std::make_unique<ReturnStatement>(safe_clone_cast<Expression>(value));
    }
    const std::unique_ptr<Expression>& getValue() const { return value; }
};

class BreakStatement : public Statement {
public:
    std::string getTypeName() const override { return "BreakStatement"; }
    std::string toString() const override { return "break"; }

    void print(std::ostream& os, int indent = 0) const override {
        os << getIndent(indent) << "BreakStatement" << std::endl;
    }

    std::unique_ptr<ASTNode> clone() const override { return std::make_unique<BreakStatement>(); }
};

class ContinueStatement : public Statement {
public:
    std::string getTypeName() const override { return "ContinueStatement"; }
    std::string toString() const override { return "continue"; }

    void print(std::ostream& os, int indent = 0) const override {
        os << getIndent(indent) << "ContinueStatement" << std::endl;
    }

    std::unique_ptr<ASTNode> clone() const override { return std::make_unique<ContinueStatement>(); }
};

class IfStatement : public Statement {
private:
    std::unique_ptr<Expression> condition;
    std::vector<std::unique_ptr<Statement>> thenBody;
    std::vector<std::unique_ptr<Statement>> elseBody;
public:
    IfStatement(std::unique_ptr<Expression> cond, std::vector<std::unique_ptr<Statement>> thenB, std::vector<std::unique_ptr<Statement>> elseB)
        : condition(std::move(cond)), thenBody(std::move(thenB)), elseBody(std::move(elseB)) {}

    std::string getTypeName() const override { return "IfStatement"; }
    std::string toString() const override { return "if (...)"; }

    void print(std::ostream& os, int indent = 0) const override {
        os << getIndent(indent) << "IfStatement:" << std::endl;
        if (condition) condition->print(os, indent + 1);
        for (const auto& s : thenBody) s->print(os, indent + 1);
        if (!elseBody.empty()) {
            os << getIndent(indent) << "Else:" << std::endl;
            for (const auto& s : elseBody) s->print(os, indent + 1);
        }
    }

    std::unique_ptr<ASTNode> clone() const override {
        std::vector<std::unique_ptr<Statement>> thenCloned;
        for (const auto& s : thenBody) {
            thenCloned.push_back(safe_clone_cast<Statement>(s));
        }
        std::vector<std::unique_ptr<Statement>> elseCloned;
        for (const auto& s : elseBody) {
            elseCloned.push_back(safe_clone_cast<Statement>(s));
        }
        return std::make_unique<IfStatement>(safe_clone_cast<Expression>(condition), std::move(thenCloned), std::move(elseCloned));
    }
    const std::unique_ptr<Expression>& getCondition() const { return condition; }
    const std::vector<std::unique_ptr<Statement>>& getThenBody() const { return thenBody; }
    const std::vector<std::unique_ptr<Statement>>& getElseBody() const { return elseBody; }
};

class WhileStatement : public Statement {
private:
    std::unique_ptr<Expression> condition;
    std::vector<std::unique_ptr<Statement>> body;
public:
    WhileStatement(std::unique_ptr<Expression> cond, std::vector<std::unique_ptr<Statement>> b)
        : condition(std::move(cond)), body(std::move(b)) {}

    std::string getTypeName() const override { return "WhileStatement"; }
    std::string toString() const override { return "while"; }
    void print(std::ostream& os, int indent = 0) const override {
        os << getIndent(indent) << "WhileStatement:" << std::endl;
        if (condition) condition->print(os, indent + 1);
        for (const auto& s : body) s->print(os, indent + 1);
    }
    std::unique_ptr<ASTNode> clone() const override {
        std::vector<std::unique_ptr<Statement>> clonedBody;
        for (const auto& s : body) {
            clonedBody.push_back(safe_clone_cast<Statement>(s));
        }
        return std::make_unique<WhileStatement>(safe_clone_cast<Expression>(condition), std::move(clonedBody));
    }

    const std::unique_ptr<Expression>& getCondition() const { return condition; }
    const std::vector<std::unique_ptr<Statement>>& getBody() const { return body; }
};

class ForStatement : public Statement {
private:
    std::string iteratorName;
    std::unique_ptr<Expression> iterable;
    std::vector<std::unique_ptr<Statement>> body;
public:
    ForStatement(std::string iterName, std::unique_ptr<Expression> iter, std::vector<std::unique_ptr<Statement>> b)
        : iteratorName(std::move(iterName)), iterable(std::move(iter)), body(std::move(b)) {}

    std::string getTypeName() const override { return "ForStatement"; }
    std::string toString() const override { return "for"; }

    void print(std::ostream& os, int indent = 0) const override {
        os << getIndent(indent) << "ForStatement: " << iteratorName << std::endl;
        if (iterable) iterable->print(os, indent + 1);
        for (const auto& s : body) s->print(os, indent + 1);
    }

    std::unique_ptr<ASTNode> clone() const override {
        std::vector<std::unique_ptr<Statement>> clonedBody;
        for (const auto& s : body) {
            clonedBody.push_back(safe_clone_cast<Statement>(s));
        }
        return std::make_unique<ForStatement>(iteratorName, safe_clone_cast<Expression>(iterable), std::move(clonedBody));
    }

    const std::string& getIteratorName() const { return iteratorName; }
    const std::unique_ptr<Expression>& getIterable() const { return iterable; }
    const std::vector<std::unique_ptr<Statement>>& getBody() const { return body; }
};

class FunctionCall : public Expression {
private:
    std::unique_ptr<Expression> function;
    std::vector<std::unique_ptr<Expression>> arguments;

public:
    template<ExpressionType FuncType, ExpressionType... ArgTypes>
    FunctionCall(std::unique_ptr<FuncType> func, std::unique_ptr<ArgTypes>... args)
        : function(std::move(func)) {
        arguments.reserve(sizeof...(args));
        (arguments.push_back(std::move(args)), ...);
    }

    FunctionCall(std::unique_ptr<Expression> func, std::vector<std::unique_ptr<Expression>> args)
        : function(std::move(func)), arguments(std::move(args)) {}

    std::string getTypeName() const override { return "FunctionCall"; }

    std::string toString() const override {
        std::string result = function->toString() + "(";
        for (size_t i = 0; i < arguments.size(); ++i) {
            if (i > 0) result += ", ";
            result += arguments[i]->toString();
        }
        result += ")";
        return result;
    }

    void print(std::ostream& os, int indent = 0) const override {
        os << getIndent(indent) << "FunctionCall:" << std::endl;
        function->print(os, indent + 1);
        os << getIndent(indent + 1) << "Arguments:" << std::endl;
        for (const auto& arg : arguments) {
            arg->print(os, indent + 2);
        }
    }

    std::unique_ptr<ASTNode> clone() const override {
        std::vector<std::unique_ptr<Expression>> clonedArgs;
        for (const auto& arg : arguments) {
            clonedArgs.push_back(safe_clone_cast<Expression>(arg));
        }
        return std::make_unique<FunctionCall>(
            safe_clone_cast<Expression>(function), std::move(clonedArgs));
    }

    const std::unique_ptr<Expression>& getFunction() const { return function; }
    const std::vector<std::unique_ptr<Expression>>& getArguments() const { return arguments; }
    
    template<size_t N>
    constexpr bool hasExactlyArgs() const {
        return arguments.size() == N;
    }
};

class Assignment : public Statement {
private:
    std::string variableName;
    std::unique_ptr<Expression> value;
    std::string operatorSymbol;

public:
    template<ExpressionType ValueType>
    Assignment(std::string name, std::string op, std::unique_ptr<ValueType> val)
        : variableName(std::move(name)), value(std::move(val)), operatorSymbol(std::move(op)) {}

    std::string getTypeName() const override { return "Assignment"; }
    
    std::string toString() const override {
        return variableName + " " + operatorSymbol + " " + value->toString();
    }

    void print(std::ostream& os, int indent = 0) const override {
        os << getIndent(indent) << "Assignment: " << variableName << " " << operatorSymbol << std::endl;
        value->print(os, indent + 1);
    }

    std::unique_ptr<ASTNode> clone() const override {
        return std::make_unique<Assignment>(variableName, operatorSymbol,
                                          safe_clone_cast<Expression>(value));
    }

    const std::string& getVariableName() const { return variableName; }
    const std::string& getOperator() const { return operatorSymbol; }
    const std::unique_ptr<Expression>& getValue() const { return value; }
};

class MemberAssignment : public Statement {
private:
    std::unique_ptr<Expression> object;
    std::string fieldName;
    std::unique_ptr<Expression> value;
    std::string operatorSymbol;
public:
    MemberAssignment(std::unique_ptr<Expression> obj, std::string field, std::string op, std::unique_ptr<Expression> val)
        : object(std::move(obj)), fieldName(std::move(field)), value(std::move(val)), operatorSymbol(std::move(op)) {}

    std::string getTypeName() const override { return "MemberAssignment"; }
    std::string toString() const override {
        return object->toString() + "." + fieldName + " " + operatorSymbol + " " + value->toString();
    }

    void print(std::ostream& os, int indent = 0) const override {
        os << getIndent(indent) << "MemberAssignment: " << fieldName << " " << operatorSymbol << std::endl;
        if (object) object->print(os, indent + 1);
        if (value) value->print(os, indent + 1);
    }

    std::unique_ptr<ASTNode> clone() const override {
        return std::make_unique<MemberAssignment>(safe_clone_cast<Expression>(object), fieldName, operatorSymbol, safe_clone_cast<Expression>(value));
    }
    const std::unique_ptr<Expression>& getObject() const { return object; }
    const std::string& getFieldName() const { return fieldName; }
    const std::unique_ptr<Expression>& getValue() const { return value; }
    const std::string& getOperator() const { return operatorSymbol; }
};

class TypeDefinition : public Statement {
private:
    std::string name;
    std::vector<std::string> fields;
public:
    TypeDefinition(std::string n, std::vector<std::string> f) : name(std::move(n)), fields(std::move(f)) {}

    std::string getTypeName() const override { return "TypeDefinition"; }
    std::string toString() const override { return "type " + name; }

    void print(std::ostream& os, int indent = 0) const override {
        os << getIndent(indent) << "TypeDefinition: " << name << std::endl;
        for (const auto& f : fields) 
            os << getIndent(indent+1) << f << std::endl;
    }
    
    std::unique_ptr<ASTNode> clone() const override {
        return std::make_unique<TypeDefinition>(name, fields);
    }
    const std::string& getName() const { return name; }
    const std::vector<std::string>& getFields() const { return fields; }
};

class ASTFactory {
public:
    template<Numeric T>
    static std::unique_ptr<NumberLiteral> createNumber(T value) {
        return std::make_unique<NumberLiteral>(static_cast<double>(value));
    }

    template<StringLike T>
    static std::unique_ptr<StringLiteral> createString(T&& value) {
        return std::make_unique<StringLiteral>(std::string(std::forward<T>(value)));
    }

    static std::unique_ptr<BooleanLiteral> createBoolean(bool value) {
        return std::make_unique<BooleanLiteral>(value);
    }

    static std::unique_ptr<NilLiteral> createNil() {
        return std::make_unique<NilLiteral>();
    }

    template<ExpressionType... Exprs>
    static std::unique_ptr<ListLiteral> createList(std::unique_ptr<Exprs>... exprs) {
        return std::make_unique<ListLiteral>(std::move(exprs)...);
    }

    template<ExpressionType L, ExpressionType R>
    static std::unique_ptr<BinaryOperation> createBinaryOp(
        std::unique_ptr<L> left, std::string op, std::unique_ptr<R> right) {
        return std::make_unique<BinaryOperation>(std::move(left), std::move(op), std::move(right));
    }
};

template<typename T>
constexpr bool is_valid_ast_node_v = ASTNodeType<T>;

static_assert(is_valid_ast_node_v<NumberLiteral>, "NumberLiteral should be valid AST node");
static_assert(is_valid_ast_node_v<BinaryOperation>, "BinaryOperation should be valid AST node");