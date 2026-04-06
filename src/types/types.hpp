#pragma once

#include <variant>
#include <memory>
#include <vector>
#include <string>
#include <concepts>
#include <ostream>
#include <sstream>
#include <type_traits>
#include <functional>
#include <optional>
#include <unordered_map>

struct ValueList;
struct UserFunction;
struct UserType;
struct UserObject;
class Statement;
class Environment;

using Value = std::variant<std::nullptr_t, double, std::string, bool, std::shared_ptr<ValueList>,
                           std::shared_ptr<UserFunction>, std::shared_ptr<UserType>, std::shared_ptr<UserObject>
>;

template<class... Ts>
struct overload : Ts... {
    using Ts::operator()...; 
};

template<class... Ts>
overload(Ts...) -> overload<Ts...>;

namespace detail {
    template <typename Default, typename Void, template<class...> class Op, class... Args>
    struct detector {
        using value_t = std::false_type;
        using type = Default;
    };

    template <typename Default, template<class...> class Op, class... Args>
    struct detector<Default, std::void_t<Op<Args...>>, Op, Args...> {
        using value_t = std::true_type;
        using type = Op<Args...>;
    };
}

template <template<class...> class Op, class... Args>
using is_detected = typename detail::detector<void, void, Op, Args...>::value_t;

template <template<class...> class Op, class... Args>
constexpr bool is_detected_v = is_detected<Op, Args...>::value;

template<typename T>
concept Numeric = std::is_arithmetic_v<T>;

template<typename T>
concept StringLike = std::is_convertible_v<T, std::string>;

template<typename T>
concept Printable = requires(T t) {
    std::declval<std::ostream&>() << t;
};

template<typename T>
concept Container = requires(T t) {
    t.begin();
    t.end();
    t.size();
    typename T::value_type;
};

template<typename T>
constexpr bool is_value_constructible_v = std::is_constructible_v<Value, T>;

template<typename T>
concept ValueConvertible = is_value_constructible_v<T>;

template<typename T, typename = void>
struct has_size : std::false_type {};

template<typename T>
struct has_size<T, std::void_t<decltype(std::declval<T>().size())>> : std::true_type {};

template<typename T>
constexpr bool has_size_v = has_size<T>::value;

template<typename T, typename = void>
struct has_empty : std::false_type {};

template<typename T>
struct has_empty<T, std::void_t<decltype(std::declval<T>().empty())>> : std::true_type {};

template<typename T>
constexpr bool has_empty_v = has_empty<T>::value;

template<typename... Types>
constexpr bool all_numeric_v = (std::is_arithmetic_v<std::decay_t<Types>> && ...);

template<typename... Types>
constexpr bool any_string_v = (std::is_same_v<std::decay_t<Types>, std::string> || ...);

template<typename... Types>
constexpr bool all_convertible_to_value_v = (is_value_constructible_v<Types> && ...);

template<typename T>
concept HasEvaluate = requires(T t) { t.evaluate(); };

template<typename T>
constexpr bool has_evaluate_v = HasEvaluate<T>;

template<typename T>
using remove_cvref_t = std::remove_cvref_t<T>;

template<typename T>
struct is_value_variant : std::false_type {};

template<typename... Types>
struct is_value_variant<std::variant<Types...>> : std::true_type {};

template<typename T>
constexpr bool is_value_variant_v = is_value_variant<T>::value;

template<typename... Args>
std::vector<Value> make_value_pack(Args&&... args) {
    static_assert(all_convertible_to_value_v<Args...>,
                  "All arguments must be convertible to Value");

    std::vector<Value> result;
    result.reserve(sizeof...(Args));
    (result.emplace_back(static_cast<Value>(std::forward<Args>(args))), ...);
    return result;
}

template<Numeric T>
Value to_value(T&& val) {
    return static_cast<double>(std::forward<T>(val));
}

template<StringLike T>
Value to_value(T&& val) {
    return std::string(std::forward<T>(val));
}

inline Value to_value(bool val) { return val; }
inline Value to_value(std::nullptr_t) { return nullptr; }

struct ValueList {
    std::vector<Value> elements;
    ValueList();
    explicit ValueList(std::vector<Value> elems);

    bool empty() const;
    size_t size() const;
};

struct UserType {
    std::string name;
    std::vector<std::string> fields;
    
    UserType(std::string n, std::vector<std::string> f) 
        ;
};

struct UserObject {
    std::shared_ptr<UserType> type;
    std::vector<Value> values;
    std::unordered_map<std::string, Value> extra_fields;
    
    UserObject(std::shared_ptr<UserType> t, std::vector<Value> v);
};

struct UserFunction {
    std::string name;
    std::vector<std::string> parameters;
    std::vector<std::unique_ptr<class Statement>> body;
    std::shared_ptr<class Environment> closure;

    UserFunction(std::string n, std::vector<std::string> params,
                std::vector<std::unique_ptr<class Statement>>&& b,
                std::shared_ptr<class Environment> c);
};

class ReturnException : public std::exception {
public:
    Value value;
    ReturnException(Value v);
};

class BreakException : public std::exception {};
class ContinueException : public std::exception {};

template<typename ExceptionType, typename... Args>
void throw_with_args(Args&&... args) {
    std::ostringstream os;
    (os << ... << std::forward<Args>(args));
    using MsgT = std::string;
    static_assert(std::is_constructible_v<ExceptionType, MsgT>,
                  "ExceptionType must be constructible from std::string when using throw_with_args");
    throw ExceptionType(os.str());
}