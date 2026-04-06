#include "types.hpp"
#include "../ast/ast.hpp"

UserFunction::UserFunction(std::string n, std::vector<std::string> params,
                 std::vector<std::unique_ptr<Statement>>&& b,
                 std::shared_ptr<Environment> c)
    : name(std::move(n)), parameters(std::move(params)), body(std::move(b)), closure(std::move(c)) {}

ValueList::ValueList() = default;
ValueList::ValueList(std::vector<Value> elems) : elements(std::move(elems)) {}

bool ValueList::empty() const { return elements.empty(); }
size_t ValueList::size() const { return elements.size(); }

UserType::UserType(std::string n, std::vector<std::string> f)
    : name(std::move(n)), fields(std::move(f)) {}

UserObject::UserObject(std::shared_ptr<UserType> t, std::vector<Value> v)
    : type(std::move(t)), values(std::move(v)) {}

ReturnException::ReturnException(Value v) : value(std::move(v)) {}