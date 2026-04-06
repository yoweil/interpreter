#pragma once

#include "../ast/ast.hpp"
#include "../lexer/lexer.hpp"
#include "../types/types.hpp"
#include <vector>
#include <memory>
#include <stdexcept>
#include <concepts>
#include <type_traits>
#include <optional>
#include <string>
#include <sstream>
#include <unordered_map>
#include <functional>
#include <type_traits>
#include <typeinfo>

class ParseError : public std::runtime_error {
public:
    template<typename... MsgArgs>
    explicit ParseError(MsgArgs&&... args)
        : std::runtime_error(construct_message(std::forward<MsgArgs>(args)...)) {}

private:
    template <typename Os, typename T, typename = void>
    struct can_stream : std::false_type {};

    template <typename Os, typename T>
    struct can_stream<Os, T, std::void_t<decltype(std::declval<Os&>() << std::declval<T>())>> : std::true_type {};

    template <typename T>
    static std::string to_string_fallback(const T& v) {
        if constexpr (can_stream<std::ostringstream, T>::value) {
            std::ostringstream os;
            os << v;
            return os.str();
        } else {
            return std::string("<unprintable ") + typeid(T).name() + ">";
        }
    }

    template <typename... MsgArgs>
    static std::string construct_message(MsgArgs&&... args) {
        std::ostringstream os;
        ((os << to_string_fallback(std::forward<MsgArgs>(args))), ...);
        return os.str();
    }
};

template<typename T>
concept TokenContainer = requires(T t, size_t i) {
    { t.size() } -> std::convertible_to<size_t>;
    { t[i] } -> std::convertible_to<std::unique_ptr<Token>&>;
};

template<typename T>
concept Parsable = requires(T t) {
    { t.parse() } -> std::convertible_to<std::unique_ptr<class Program>>;
};

template<typename TokenPtr>
auto is_token_type(const TokenPtr& token, const std::string& type)
    -> std::enable_if_t<requires { token->getTypeName(); }, bool>;

template<typename TokenPtr, typename ValueType>
auto token_has_lexeme(const TokenPtr& token, ValueType&& lexeme)
    -> std::enable_if_t<requires { token->getLexeme(); }, bool>;

template<typename TokenPtr, typename... Values>
bool token_matches_any(const TokenPtr& token, Values&&... values);

template<typename Derived>
class ParserBase {
protected:
    std::vector<std::unique_ptr<Token>> tokens;
    size_t current = 0;
    Derived& derived() { return static_cast<Derived&>(*this); }
    const Derived& derived() const { return static_cast<const Derived&>(*this); }

public:
    ParserBase(std::vector<std::unique_ptr<Token>> toks);

    template<typename T = Derived>
    auto parse() -> std::unique_ptr<Program> requires Parsable<T>;

protected:
    bool isAtEnd() const;
    Token* peek(size_t offset = 0) const;
    Token* previous() const;
    Token* advance();

    template<typename... Types>
    bool check() const;

    template<typename... Values>
    bool checkLexeme(Values&&... values) const;

    template<typename ExpectedType, typename... Args>
    Token* consume(Args&&... args);

    void synchronize();
};

class Parser : public ParserBase<Parser> {
private:
    struct ParserState {
        size_t position;
        std::string context;

        ParserState(size_t pos, std::string ctx) : position(pos), context(std::move(ctx)) {}
    };
    std::vector<ParserState> state_stack;

public:
    Parser(std::vector<std::unique_ptr<Token>> tokens);

    std::unique_ptr<class Program> parseProgram();

    std::unique_ptr<class Program> parse() {
        return parseProgram();
    }

private:
    std::unique_ptr<Statement> parseStatement();
    template<typename T = void>
    std::enable_if_t<std::is_void_v<T>, bool> isAssignment() const;

    std::unique_ptr<Expression> parseExpression(int minPrec = 0);
    std::unique_ptr<Expression> parsePrimary();
    static constexpr int getOperatorPrecedence(const std::string_view op);
    bool isBinaryOperator(const std::string& op) const;

    template<typename... ExpectedTypes>
    std::vector<std::unique_ptr<Expression>> parseArguments();

    std::unique_ptr<Statement> parseIfStatement(bool consumeEnd = true);
    template<typename... Terminators>
    std::vector<std::unique_ptr<Statement>> parseStatementBlock(Terminators&&... terminators);

    std::unique_ptr<Expression> unary();
    std::unique_ptr<Expression> listLiteral();
    std::unique_ptr<Expression> functionLiteral();
    std::unique_ptr<Expression> postfix();
    std::unique_ptr<Statement> assignmentStatement();
    std::unique_ptr<Statement> expressionStatement();
    std::unique_ptr<Statement> whileStatement();
    std::unique_ptr<Statement> forStatement();
    std::unique_ptr<Statement> returnStatement();
    std::unique_ptr<Statement> breakStatement();
    std::unique_ptr<Statement> continueStatement();
    std::unique_ptr<Statement> typeDefinition();
};

template<TokenContainer Container>
std::unique_ptr<Parser> createParser(Container&& tokens);

template<typename T>
using parser_creation_t = decltype(Parser(std::declval<T>()));
template<typename T>
constexpr bool can_create_parser_v = ::is_detected_v<parser_creation_t, T>;

static_assert(can_create_parser_v<std::vector<std::unique_ptr<Token>>>,
              "Should be able to create parser with token vector");
