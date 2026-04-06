#include "interpreter.h"
#include "../src/lexer/lexer.hpp"
#include "../src/parser/parser.hpp"
#include "../src/stdlib/lib.hpp"
#include <cmath>
#include <cstddef>
#include <sstream>

Environment::Environment(std::shared_ptr<Environment> p) : parent(p) {}

template <ValueConvertible T> void Environment::define(const std::string& name, T&& value) {
    variables[name] = to_value(std::forward<T>(value));
}
void Environment::define(const std::string& name, Value value) {
    variables[name] = std::move(value);
}

Value Environment::get(const std::string& name) {
    if (auto it = variables.find(name); it != variables.end()) {
        return it->second;
    }
    if (parent) {
        return parent->get(name);
    }
    throw_with_args<std::runtime_error>("Undefined variable '", name, "'");
    return nullptr;
}

bool Environment::has(const std::string& name) const {
    if (auto it = variables.find(name); it != variables.end()) {
        return true;
    }
    if (parent) {
        return parent->has(name);
    }
    return false;
}

template <ValueConvertible T> void Environment::assign(const std::string& name, T&& value) {
    if (auto it = variables.find(name); it != variables.end()) {
        it->second = to_value(std::forward<T>(value));
        return;
    }
    if (parent) {
        parent->assign(name, std::forward<T>(value));
        return;
    }
    throw_with_args<std::runtime_error>("Undefined variable '", name, "'");
}

void Environment::assign(const std::string& name, Value value) {
    if (auto it = variables.find(name); it != variables.end()) {
        it->second = std::move(value);
        return;
    }
    if (parent) {
        parent->assign(name, std::move(value));
        return;
    }
    throw_with_args<std::runtime_error>("Undefined variable '", name, "'");
}

template void Environment::define<double>(const std::string&, double&&);
template void Environment::define<std::string>(const std::string&, std::string&&);
template void Environment::define<bool>(const std::string&, bool&&);
template void Environment::assign<double>(const std::string&, double&&);
template void Environment::assign<std::string>(const std::string&, std::string&&);
template void Environment::assign<bool>(const std::string&, bool&&);

bool ValueOperations::isTruthy(const Value& value) {
    return std::visit(
        overload{[](std::nullptr_t) { return false; }, 
            [](bool b) { return b; },
            [](double d) { return d != 0.0; }, [](const std::string& s) { return !s.empty(); },
            [](const std::shared_ptr<ValueList>& list) { return list && !list->empty(); },
            [](const auto& ptr) { return static_cast<bool>(ptr); }},
        value);
}

std::string ValueOperations::toString(const Value& value) {
    return std::visit(
        overload{[](std::nullptr_t) -> std::string { return "nil"; },
            [](double d) -> std::string {
                if (d == std::floor(d)) {
                    return std::to_string(static_cast<long long>(d));
                }
                return std::to_string(d);
            },
            [](const std::string& s) -> std::string { return s; },
            [](bool b) -> std::string { return b ? "true" : "false"; },
            [](const std::shared_ptr<ValueList>& list) -> std::string {
                if (!list) {
                    return "nil";
                }
                std::string result = "[";
                for (size_t i = 0; i < list->elements.size(); ++i) {
                    if (i > 0) {
                        result += ", ";
                    }
                    result += toString(list->elements[i]);
                }
                result += "]";
                return result;
            },
            [](const std::shared_ptr<UserFunction>& func) -> std::string {
                return func ? func->name : "nil";
            },
            [](const auto& ptr) -> std::string { return ptr ? "object" : "nil"; }},
        value);
}

bool ValueOperations::areEqual(const Value& left, const Value& right) {
    if (left.index() != right.index()) {
        return false;
    }
    return std::visit(overload{[&](const std::shared_ptr<ValueList>& l) -> bool {
                const auto& r = std::get<std::shared_ptr<ValueList>>(right);
                if (!l && !r) {
                    return true;
                }
                if (!l || !r) {
                    return false;
                }
                if (l->elements.size() != r->elements.size()) {
                    return false;
                }
                return std::equal(l->elements.begin(), l->elements.end(),
                    r->elements.begin(),
                    [](const Value& a, const Value& b) {
                        return areEqual(a, b);
                    });
            },
            [&](const std::nullptr_t&) -> bool { return true; },
            [&](const std::shared_ptr<UserFunction>&) -> bool {
                const auto& rl = std::get<std::shared_ptr<UserFunction>>(right);
                return std::get<std::shared_ptr<UserFunction>>(left) == rl;
            },
            [&](const std::shared_ptr<UserType>&) -> bool {
                const auto& rl = std::get<std::shared_ptr<UserType>>(right);
                return std::get<std::shared_ptr<UserType>>(left) == rl;
            },
            [&](const std::shared_ptr<UserObject>& lo) -> bool {
                const auto& ro = std::get<std::shared_ptr<UserObject>>(right);
                if (!lo && !ro) {
                    return true;
                }
                if (!lo || !ro) {
                    return false;
                }
                if (lo->type->name != ro->type->name) {
                    return false;
                }
                if (lo->values.size() != ro->values.size()) {
                    return false;
                }
                for (size_t i = 0; i < lo->values.size(); ++i) {
                    if (!areEqual(lo->values[i], ro->values[i])) {
                        return false;
                    }
                }
                if (lo->extra_fields.size() != ro->extra_fields.size()) {
                    return false;
                }
                for (const auto& kv : lo->extra_fields) {
                    auto it = ro->extra_fields.find(kv.first);
                    if (it == ro->extra_fields.end()) {
                        return false;
                    }
                    if (!areEqual(kv.second, it->second)) {
                        return false;
                    }
                }
                return true;
            },
            [&](auto const& l) -> bool {
                using T = std::decay_t<decltype(l)>;
                const auto& r = std::get<T>(right);
                return l == r;
            }},
    left);
}

template <typename Op>
BinaryOperationHandler<Op>::BinaryOperationHandler(Op op, std::string name)
    : operation(op), op_name(std::move(name))
{
}

template <typename Op>
Value BinaryOperationHandler<Op>::operator()(const Value& left, const Value& right)
{
    return std::visit(overload{[this](double l, double r) -> Value {
            if constexpr (std::is_same_v<Op, std::plus<>>) {
                return l + r;
            }
            else if constexpr (std::is_same_v<Op, std::minus<>>) {
                return l - r;
            }
            else if constexpr (std::is_same_v<Op, std::multiplies<>>) {
                return l * r;
            }
            else if constexpr (std::is_same_v<Op, std::divides<>>) {
                if (r == 0) {
                    throw_with_args<std::runtime_error>("Division by zero");
                }
                return l / r;
            }
            else {
                return operation(l, r);
            }
        },
        [this](const std::string& l, const std::string& r) -> Value {
            if constexpr (std::is_same_v<Op, std::plus<>>) {
                return l + r;
            }
            else {
                throw_with_args<std::runtime_error>("Invalid string operation: ", op_name);
                return nullptr;
            }
        },
        [this](const std::shared_ptr<ValueList>& l,
            const std::shared_ptr<ValueList>& r) -> Value {
            if constexpr (std::is_same_v<Op, std::plus<>>) {
                if (!l || !r) {
                    throw_with_args<std::runtime_error>("Cannot concatenate null lists");
                }
                auto result = std::make_shared<ValueList>();
                result->elements = l->elements;
                result->elements.insert(result->elements.end(), r->elements.begin(),
                                        r->elements.end());
                return result;
            }
            else {
                throw_with_args<std::runtime_error>("Invalid list operation: ", op_name);
                return nullptr;
            }
        },
        [this](const std::shared_ptr<ValueList>& l, double times) -> Value {
            if constexpr (std::is_same_v<Op, std::multiplies<>>) {
                if (!l) {
                    throw_with_args<std::runtime_error>("Cannot repeat null list");
                }
                int count = static_cast<int>(times);
                if (count <= 0) {
                    return std::make_shared<ValueList>();
                }
                auto result = std::make_shared<ValueList>();
                for (int i = 0; i < count; ++i) {
                    result->elements.insert(result->elements.end(), l->elements.begin(),
                                            l->elements.end());
                }
                return result;
            }
            throw_with_args<std::runtime_error>("Invalid list operation: ", op_name);
            return nullptr;
        },
        [this](double times, const std::shared_ptr<ValueList>& l) -> Value {
            return (*this)(l, times);
        },
        [this](const std::string& s, double times) -> Value {
            if constexpr (std::is_same_v<Op, std::multiplies<>>) {
                int count = static_cast<int>(times);
                if (count <= 0) return std::string{};
                std::string result;
                result.reserve(s.size() * count);
                for (int i = 0; i < count; ++i) {
                    result += s;
                }
                return result;
            }
            throw_with_args<std::runtime_error>("Invalid operands for ", op_name);
            return nullptr;
        },
        [this](double times, const std::string& s) -> Value { return (*this)(s, times); },
        [this](const auto&, const auto&) -> Value {
            throw_with_args<std::runtime_error>("Invalid operands for ", op_name,
                                                " operator");
            return nullptr;
        }},
    left, right);
}

template class BinaryOperationHandler<std::plus<>>;
template class BinaryOperationHandler<std::minus<>>;
template class BinaryOperationHandler<std::multiplies<>>;
template class BinaryOperationHandler<std::divides<>>;

ScriptInterpreter::ScriptInterpreter(std::ostream& out)
    : environment(std::make_shared<Environment>()), output(&out) {
    setupOperations();
    registerStdFunctions();
}

void ScriptInterpreter::interpret(const Program& program) {
    for (const auto& statement : program.getStatements()) {
        execute(*statement);
    }
}

Value ScriptInterpreter::evaluate(const Expression& expr) { return evaluateExpression(expr); }

void ScriptInterpreter::execute(const Statement& stmt) { executeStatement(stmt); }

void ScriptInterpreter::setupOperations() {
    auto registerBinaryOp = [this]<typename Op>(const std::string& name, Op op) {
        binary_ops[name] = BinaryOperationHandler(op, name);
    };
    registerBinaryOp("+", std::plus<>{});
    registerBinaryOp("-", std::minus<>{});
    registerBinaryOp("*", std::multiplies<>{});
    registerBinaryOp("/", std::divides<>{});

    binary_ops["=="] = [](const Value& l, const Value& r) {
        return ValueOperations::areEqual(l, r);
    };
    binary_ops["!="] = [](const Value& l, const Value& r) {
        return !ValueOperations::areEqual(l, r);
    };
    binary_ops["^"] = [](const Value& l, const Value& r) -> Value {
        return std::visit(overload{[](double base, double exp) -> Value {
            return std::pow(base, exp);
            },
            [](const auto&, const auto&) -> Value {
                throw_with_args<std::runtime_error>("Power operation requires numbers");
                return nullptr;
            }},
        l, r);
    };
    binary_ops["and"] = [this](const Value& l, const Value& r) -> Value {
        return ValueOperations::isTruthy(l) ? ValueOperations::isTruthy(r) : false;
    };
    binary_ops["or"] = [this](const Value& l, const Value& r) -> Value {
        return ValueOperations::isTruthy(l) ? true : ValueOperations::isTruthy(r);
    };
    binary_ops["<"] = [](const Value& l, const Value& r) -> Value {
        return std::visit(overload{[](double a, double b) -> Value { return a < b; },
            [](const std::string& a, const std::string& b) -> Value { return a < b; },
            [](const auto&, const auto&) -> Value {
                throw std::runtime_error("Invalid operands for <");
            }},
        l, r);
    };
    binary_ops[">"] = [](const Value& l, const Value& r) -> Value {
        return std::visit(overload{[](double a, double b) -> Value { return a > b; },
            [](const std::string& a, const std::string& b) -> Value { return a > b; },
            [](const auto&, const auto&) -> Value {
                throw std::runtime_error("Invalid operands for >");
            }},
        l, r);
    };
    binary_ops["<="] = [](const Value& l, const Value& r) -> Value {
        return std::visit(overload{[](double a, double b) -> Value { return a <= b; },
            [](const std::string& a, const std::string& b) -> Value { return a <= b; },
            [](const auto&, const auto&) -> Value {
                throw std::runtime_error("Invalid operands for <=");
            }},
        l, r);
    };
    binary_ops[">="] = [](const Value& l, const Value& r) -> Value {
        return std::visit(overload{[](double a, double b) -> Value { return a >= b; },
            [](const std::string& a, const std::string& b) -> Value { return a >= b; },
            [](const auto&, const auto&) -> Value {
                throw std::runtime_error("Invalid operands for >=");
            }},
        l, r);
    };

    unary_ops["!"] = [](const Value& v) -> Value { return !ValueOperations::isTruthy(v); };
    unary_ops["not"] = unary_ops["!"];
    unary_ops["-"] = [](const Value& v) -> Value {
        return std::visit(overload{[](double d) -> Value { return -d; },
            [](const auto&) -> Value {
                throw_with_args<std::runtime_error>(
                    "Unary minus requires number");
                return nullptr;
            }},
        v);
    };
    unary_ops["+"] = [](const Value& v) -> Value {
        return std::visit(overload{[](double d) -> Value { return d; },
            [](const auto&) -> Value {
                throw_with_args<std::runtime_error>(
                    "Unary plus requires number");
                return nullptr;
            }},
        v);
    };
}

void ScriptInterpreter::registerStdFunctions() { StandardLibrary::Functions(*this); }

void ScriptInterpreter::registerFunction(const std::string& name,
                                         std::function<Value(const std::vector<Value>&)> func) {
    native_functions[name] = std::move(func);
}

std::ostream& ScriptInterpreter::getOutput() { return *output; }

Value ScriptInterpreter::evaluateExpression(const Expression& expr) {
    if (auto num = expr.as<NumberLiteral>()) {
        return num->getValue();
    }
    if (auto str = expr.as<StringLiteral>()) {
        return str->getValue();
    }
    if (auto b = expr.as<BooleanLiteral>()) {
        return b->getValue();
    }
    if (auto id = expr.as<Identifier>()) {
        return environment->get(id->getName());
    }

    if (auto mem = expr.as<MemberAccess>()) {
        auto objVal = evaluateExpression(*mem->getObject());
        if (auto pobj = std::get_if<std::shared_ptr<UserObject>>(&objVal)) {
            auto o = *pobj;
            if (!o) {
                return nullptr;
            }
            auto& fields = o->type->fields;
            auto it = std::find(fields.begin(), fields.end(), mem->getFieldName());
            if (it != fields.end()) {
                size_t idx = std::distance(fields.begin(), it);
                if (idx >= o->values.size()) {
                    return nullptr;
                }
                return o->values[idx];
            }
            auto it2 = o->extra_fields.find(mem->getFieldName());
            if (it2 != o->extra_fields.end()){
                return it2->second;
            }
            throw_with_args<std::runtime_error>("Unknown field: ", mem->getFieldName());
        }
        throw_with_args<std::runtime_error>("Member access on non-object");
    }
    if (auto bin = expr.as<BinaryOperation>()) {
        auto l = evaluateExpression(*bin->getLeft());
        auto r = evaluateExpression(*bin->getRight());
        auto it = binary_ops.find(bin->getOperator());
        if (it == binary_ops.end()) {
            throw_with_args<std::runtime_error>("Unknown binary operator: ", bin->getOperator());
        }
        return it->second(l, r);
    }
    if (auto un = expr.as<UnaryOperation>()) {
        auto val = evaluateExpression(*un->getOperand());
        auto it = unary_ops.find(un->getOperator());
        if (it == unary_ops.end()) {
            throw_with_args<std::runtime_error>("Unknown unary operator: ", un->getOperator());
        }
        return it->second(val);
    }
    if (auto call = expr.as<FunctionCall>()) {
        std::string funcName;
        if (auto fident = call->getFunction()->as<Identifier>()) {
            funcName = fident->getName();
            std::vector<Value> args;
            for (const auto& a : call->getArguments()) {
                args.push_back(evaluateExpression(*a));
            }

            if (!funcName.empty() && native_functions.count(funcName)) {
                return native_functions[funcName](args);
            }
            if (!funcName.empty()) {
                Value v = environment->get(funcName);
                if (auto ptype = std::get_if<std::shared_ptr<UserType>>(&v)) {
                    auto t = *ptype;
                    if (!t) {
                        throw_with_args<std::runtime_error>("Invalid type in constructor call");
                    }
                    if (args.size() != t->fields.size())
                        throw_with_args<std::runtime_error>("Constructor arity mismatch");
                    auto obj = std::make_shared<UserObject>(t, args);
                    return obj;
                }
                if (auto pf = std::get_if<std::shared_ptr<UserFunction>>(&v)) {
                    auto userFunc = *pf;
                    auto savedEnv = environment;
                    auto callEnv = std::make_shared<Environment>(userFunc->closure);
                    const auto& params = userFunc->parameters;

                    for (size_t i = 0; i < params.size() && i < args.size(); ++i) {
                        callEnv->define(params[i], args[i]);
                    }

                    for (size_t i = args.size(); i < params.size(); ++i) {
                        callEnv->define(params[i], nullptr);
                    }

                    environment = callEnv;
                    call_stack.push_back(userFunc->name.empty() ? funcName : userFunc->name);
                    try {
                        for (const auto& s : userFunc->body) {
                            executeStatement(*s);
                        }
                    }
                    catch (const ReturnException& r) {
                        environment = savedEnv;
                        call_stack.pop_back();
                        return r.value;
                    }
                    environment = savedEnv;
                    call_stack.pop_back();
                    return nullptr;
                }
            }
            throw_with_args<std::runtime_error>("Unknown function: ", funcName);
        }

        auto funcVal = evaluateExpression(*call->getFunction());
        if (auto ptype = std::get_if<std::shared_ptr<UserType>>(&funcVal)) {
            auto t = *ptype;
            if (!t) {
                throw_with_args<std::runtime_error>("Invalid type in constructor call");
            }

            std::vector<Value> args;
            for (const auto& a : call->getArguments()) {
                args.push_back(evaluateExpression(*a));
            }

            if (args.size() != t->fields.size())
                throw_with_args<std::runtime_error>("Constructor arity mismatch");
            auto obj = std::make_shared<UserObject>(t, args);
            return obj;
        }
        if (auto pf = std::get_if<std::shared_ptr<UserFunction>>(&funcVal)) {
            auto userFunc = *pf;

            std::vector<Value> args;
            if (auto mem = call->getFunction()->as<MemberAccess>()) {
                auto objVal = evaluateExpression(*mem->getObject());
                args.push_back(objVal);
            }
            for (const auto& a : call->getArguments())
                args.push_back(evaluateExpression(*a));
            auto savedEnv = environment;
            auto callEnv = std::make_shared<Environment>(userFunc->closure);
            const auto& params = userFunc->parameters;
            for (size_t i = 0; i < params.size() && i < args.size(); ++i) {
                callEnv->define(params[i], args[i]);
            }
            for (size_t i = args.size(); i < params.size(); ++i)
                callEnv->define(params[i], nullptr);
            environment = callEnv;
            call_stack.push_back(userFunc->name.empty() ? std::string("<anonymous>") : userFunc->name);
            try {
                for (const auto& s : userFunc->body) {
                    executeStatement(*s);
                }
            }
            catch (const ReturnException& r) {
                environment = savedEnv;
                call_stack.pop_back();
                return r.value;
            }
            environment = savedEnv;
            call_stack.pop_back();
            return nullptr;
        }
        throw_with_args<std::runtime_error>("Unsupported function expression");
    }
    if (auto list = expr.as<ListLiteral>()) {
        auto vl = std::make_shared<ValueList>();
        for (const auto& e : list->getElements()) {
            vl->elements.push_back(evaluateExpression(*e));
        }
        return vl;
    }

    if (auto idx = expr.as<IndexAccess>()) {
        auto objectVal = evaluateExpression(*idx->getObject());
        if (idx->getIsSlice()) {
            std::optional<int> startOpt;
            std::optional<int> endOpt;
            if (idx->getIndex()) {
                auto sVal = evaluateExpression(*idx->getIndex());
                if (auto ps = std::get_if<double>(&sVal))
                    startOpt = static_cast<int>(*ps);
                else
                    throw_with_args<std::runtime_error>("Slice start index must be a number");
            }
            if (idx->getEndIndex()) {
                auto eVal = evaluateExpression(*idx->getEndIndex());
                if (auto pe = std::get_if<double>(&eVal))
                    endOpt = static_cast<int>(*pe);
                else
                    throw_with_args<std::runtime_error>("Slice end index must be a number");
            }

            if (auto pstr = std::get_if<std::string>(&objectVal)) {
                if (!pstr) {
                    return nullptr;
                }
                const std::string& s = *pstr;
                int len = static_cast<int>(s.size());
                int start = startOpt.value_or(0);
                int end = endOpt.value_or(len);
                if (start < 0) {
                    start = len + start;
                }
                if (end < 0) {
                    end = len + end;
                }
                if (start < 0) {
                    start = 0;
                }
                if (end < 0) {
                    end = 0;
                }
                if (start > len) {
                    start = len;
                }
                if (end > len) {
                    end = len;
                }
                if (end < start) {
                    end = start;
                }
                return s.substr(static_cast<size_t>(start), static_cast<size_t>(end - start));
            }

            if (auto plist = std::get_if<std::shared_ptr<ValueList>>(&objectVal)) {
                if (!plist || !*plist) {
                    return nullptr;
                }
                const auto& vec = (*plist)->elements;
                int len = static_cast<int>(vec.size());
                int start = startOpt.value_or(0);
                int end = endOpt.value_or(len);
                if (start < 0) {
                    start = len + start;
                }
                if (end < 0) {
                    end = len + end;
                }
                if (start < 0) {
                    start = 0;
                }
                if (end < 0) {
                    end = 0;
                }
                if (start > len) {
                    start = len;
                }
                if (end > len) {
                    end = len;
                }
                if (end < start) {
                    end = start;
                }
                auto res = std::make_shared<ValueList>();
                for (int i = start; i < end; ++i) {
                    res->elements.push_back(vec[static_cast<size_t>(i)]);
                }
                return res;
            }

            throw_with_args<std::runtime_error>("Slicing unsupported for this type");
        }
        auto indexVal = evaluateExpression(*idx->getIndex());
        if (auto pstr = std::get_if<std::string>(&objectVal)) {
            if (!pstr) {
                return nullptr;
            }
            if (auto pnum = std::get_if<double>(&indexVal)) {
                int i = static_cast<int>(*pnum);
                int len = static_cast<int>(pstr->size());
                if (i < 0) {
                    i = len + i;
                }
                if (i < 0 || i >= len) { 
                    return nullptr;
                }
                return std::string(1, (*pstr)[static_cast<size_t>(i)]);
            }
            throw_with_args<std::runtime_error>("Index must be a number");
        }

        if (auto listPtr = std::get_if<std::shared_ptr<ValueList>>(&objectVal)) {
            if (!listPtr || !*listPtr) {
                return nullptr;
            }
            if (auto pnum = std::get_if<double>(&indexVal)) {
                int i = static_cast<int>(*pnum);
                if (i < 0 || static_cast<size_t>(i) >= (*listPtr)->elements.size()) {
                    return nullptr;
                }
                return (*listPtr)->elements[i];
            }
            throw_with_args<std::runtime_error>("Index must be a number");
        }
        throw_with_args<std::runtime_error>("Indexing unsupported for this type");
    }
    if (auto fdef = expr.as<FunctionDefinition>()) {
        std::vector<std::unique_ptr<Statement>> clonedBody;
        for (const auto& s : fdef->getBody()) {
            auto cloned = s->clone();
            if (auto st = dynamic_cast<Statement*>(cloned.release())) {
                clonedBody.emplace_back(st);
            }
            else {
                throw_with_args<std::runtime_error>("Failed to clone function body statement");
            }
        }
        auto userFunc = std::make_shared<UserFunction>(std::string(), fdef->getParameters(),
                                                  std::move(clonedBody), environment);
        return userFunc;
    }
    if (auto mem = expr.as<MemberAccess>()) {
        auto objVal = evaluateExpression(*mem->getObject());
        if (auto pobj = std::get_if<std::shared_ptr<UserObject>>(&objVal)) {
            auto o = *pobj;
            if (!o) {
                return nullptr;
            }
            auto& fields = o->type->fields;
            auto it = std::find(fields.begin(), fields.end(), mem->getFieldName());
            if (it == fields.end()) {
                throw_with_args<std::runtime_error>("Unknown field: ", mem->getFieldName());
            }
            size_t idx = std::distance(fields.begin(), it);
            if (idx >= o->values.size()) {
                return nullptr;
            }
            return o->values[idx];
        }
        throw_with_args<std::runtime_error>("Member access on non-object");
    }
    return nullptr;
}

void ScriptInterpreter::executeStatement(const Statement& stmt) {
    if (auto exprStmt = stmt.as<ExpressionStatement>()) {
        evaluateExpression(*exprStmt->getExpression());
        return;
    }
    if (auto tdef = stmt.as<TypeDefinition>()) {
        auto ut = std::make_shared<UserType>(tdef->getName(), tdef->getFields());
        environment->define(ut->name, Value(ut));
        return;
    }
    if (auto assign = stmt.as<Assignment>()) {
        auto val = evaluateExpression(*assign->getValue());
        if (assign->getOperator() == "=") {
            if (!environment->has(assign->getVariableName())) {
                environment->define(assign->getVariableName(), val);
            }
            else {
                environment->assign(assign->getVariableName(), std::move(val));
            }
            return;
        }
        else {
            auto current = environment->get(assign->getVariableName());
            auto it = binary_ops.find(assign->getOperator().substr(0, 1));
            if (it == binary_ops.end()) {
                throw_with_args<std::runtime_error>("Unsupported assignment op: ",
                                                    assign->getOperator());
            }
            auto res = it->second(current, val);
            environment->assign(assign->getVariableName(), res);
            return;
        }
    }
    if (auto massign = stmt.as<MemberAssignment>()) {
        auto objVal = evaluateExpression(*massign->getObject());
        if (auto pobj = std::get_if<std::shared_ptr<UserObject>>(&objVal)) {
            auto o = *pobj;
            if (!o) {
                throw_with_args<std::runtime_error>("Assign to null object");
            }

            auto& fields = o->type->fields;
            auto it = std::find(fields.begin(), fields.end(), massign->getFieldName());
            size_t idx = std::string::npos;
            if (it != fields.end()) {
                idx = std::distance(fields.begin(), it);
            }
            auto val = evaluateExpression(*massign->getValue());
            if (massign->getOperator() == "=") {
                if (idx != std::string::npos) {
                    if (idx >= o->values.size()) {
                        o->values.resize(idx + 1);
                    }
                    o->values[idx] = val;
                }
                else {
                    o->extra_fields[massign->getFieldName()] = val;
                }
                return;
            }
            else {
                Value current;
                if (idx != std::string::npos) {
                    if (idx >= o->values.size()) {
                        throw_with_args<std::runtime_error>(
                            "Field not initialized for compound assignment");
                    }
                    current = o->values[idx];
                }
                else {
                    auto it2 = o->extra_fields.find(massign->getFieldName());
                    if (it2 == o->extra_fields.end()) {
                        throw_with_args<std::runtime_error>(
                            "Field not initialized for compound assignment");
                    }
                    current = it2->second;
                }
                auto itop = binary_ops.find(massign->getOperator().substr(0, 1));
                if (itop == binary_ops.end()) {
                    throw_with_args<std::runtime_error>("Unsupported assignment op: ",
                                                        massign->getOperator());
                }
                auto res = itop->second(current, val);
                if (idx != std::string::npos) {
                    o->values[idx] = res;
                }
                else {
                    o->extra_fields[massign->getFieldName()] = res;
                }
                return;
            }
        }
        throw_with_args<std::runtime_error>("Member assignment on non-object");
    }
    if (auto ifs = stmt.as<IfStatement>()) {
        auto condVal = evaluateExpression(*ifs->getCondition());
        if (ValueOperations::isTruthy(condVal)) {
            for (const auto& s : ifs->getThenBody()) {
                executeStatement(*s);
            }
            return;
        }
        for (const auto& s : ifs->getElseBody()) {
            executeStatement(*s);
        }
        return;
    }
    if (auto wh = stmt.as<WhileStatement>()) {
        while (true) {
            auto condVal = evaluateExpression(*wh->getCondition());
            if (!ValueOperations::isTruthy(condVal))
                break;
            try {
                for (const auto& s : wh->getBody())
                    executeStatement(*s);
            }
            catch (const ContinueException&) {
                continue;
            }
            catch (const BreakException&) {
                break;
            }
        }
        return;
    }
    if (auto forS = stmt.as<ForStatement>()) {
        auto iterableVal = evaluateExpression(*forS->getIterable());
        auto listPtr = std::get_if<std::shared_ptr<ValueList>>(&iterableVal);
        if (!listPtr || !*listPtr) {
            return;
        }
        auto& elements = (*listPtr)->elements;
        for (size_t i = 0; i < elements.size(); ++i) {
            try {
                environment->define(forS->getIteratorName(), elements[i]);
                for (const auto& s : forS->getBody()) {
                    executeStatement(*s);
                }
            }
            catch (const ContinueException&) {
                continue;
            }
            catch (const BreakException&) {
                break;
            }
        }
        return;
    }
    if (auto ret = stmt.as<ReturnStatement>()) {
        Value v = nullptr;
        if (ret->getValue()) {
            v = evaluateExpression(*ret->getValue());
        }
        throw ReturnException(v);
    }
    if (auto br = stmt.as<BreakStatement>()) {
        throw BreakException();
    }
    if (auto co = stmt.as<ContinueStatement>()) {
        throw ContinueException();
    }
}

bool interpret(std::istream& input, std::ostream& output)
{
    std::string source((std::istreambuf_iterator<char>(input)), std::istreambuf_iterator<char>());
    try {
        Lexer lx(source);
        auto tokens = lx.tokenize();
        Parser parser(std::move(tokens));
        auto program = parser.parseProgram();
        if (!program) return false;
        ScriptInterpreter interpreter(output);
        interpreter.interpret(*program);
        return true;
    }
    catch (const std::exception& e) {
        return false;
    }
    catch (...) {
        return false;
    }
}