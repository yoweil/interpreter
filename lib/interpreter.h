#pragma once

#include "../src/ast/ast.hpp"
#include "../src/types/types.hpp"
#include <unordered_map>
#include <functional>
#include <concepts>
#include <variant>
#include <algorithm>
#include <memory>
#include <stdexcept>
#include <ostream>

class Program;
class Expression;
class Statement;

class Environment {
private:
    std::unordered_map<std::string, Value> variables;
    std::shared_ptr<Environment> parent;

public:
    explicit Environment(std::shared_ptr<Environment> p = nullptr);

    template<ValueConvertible T>
    void define(const std::string& name, T&& value);
    void define(const std::string& name, Value value);
    bool has(const std::string &name) const;

    Value get(const std::string& name);

    template<ValueConvertible T>
    void assign(const std::string& name, T&& value);
    void assign(const std::string& name, Value value);
};

class ValueOperations {
public:
    static bool isTruthy(const Value& value);

    static std::string toString(const Value& value);

    static bool areEqual(const Value& left, const Value& right);
};

template<typename Op>
class BinaryOperationHandler {
private:
    Op operation;
    std::string op_name;

public:
    BinaryOperationHandler(Op op, std::string name);

    Value operator()(const Value& left, const Value& right);
};

class ScriptInterpreter {
private:
    std::shared_ptr<Environment> environment;
    std::ostream* output;
    std::vector<std::string> call_stack;

    using NativeFunction = std::function<Value(const std::vector<Value>&)>;
    std::unordered_map<std::string, NativeFunction> native_functions;

    std::unordered_map<std::string, std::function<Value(const Value&, const Value&)>> binary_ops;
    std::unordered_map<std::string, std::function<Value(const Value&)>> unary_ops;

    std::unordered_map<std::string, std::shared_ptr<UserType>> user_types;

public:
    explicit ScriptInterpreter(std::ostream& out);

    void interpret(const Program& program);
    Value evaluate(const Expression& expr);
    void execute(const Statement& stmt);

    std::ostream& getOutput();

    void setupOperations();

    template<typename Op>
    void registerBinaryOp(const std::string& name, Op op);

    void registerMathFunction(const std::string& name, std::function<double(double)> func);

    Value evaluateExpression(const Expression& expr);

    void executeStatement(const Statement& stmt);

    void registerStdFunctions();
    void registerFunction(const std::string& name, std::function<Value(const std::vector<Value>&)> func);
    const std::vector<std::string>& getCallStack() const { return call_stack; }
};

bool interpret(std::istream& input, std::ostream& output);