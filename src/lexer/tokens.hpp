#pragma once
#include "../types/types.hpp"
#include <iostream>
#include <memory>
#include <string>
#include <variant>
#include <type_traits>
#include <concepts>
#include <unordered_set>

using TokenValue = std::variant<
    std::monostate,
    double,
    std::string,
    bool,
    char
>;

template<typename T>
concept TokenType = requires(T t) {
    { t.getLine() } -> std::convertible_to<size_t>;
    { t.getColumn() } -> std::convertible_to<size_t>;
    { t.getLexeme() } -> std::convertible_to<std::string>;
};

template<typename T>
concept HasValue = requires(T t) {
    { t.getValue() };
};

template<typename Derived>
class TokenBase {
protected:
    size_t line;
    size_t column;
    std::string lexeme;

public:
    TokenBase(size_t l, size_t c, std::string lex) 
        : line(l), column(c), lexeme(std::move(lex)) {}

    size_t getLine() const { return line; }
    size_t getColumn() const { return column; }
    const std::string& getLexeme() const { return lexeme; }

    std::unique_ptr<Derived> clone() const {
        return std::make_unique<Derived>(static_cast<const Derived&>(*this));
    }

    virtual ~TokenBase() = default;
};

class Token {
private:
    TokenValue value;
    std::string lexeme;
    size_t line, column;
    std::string type_name;

public:
    Token(TokenValue val, std::string lex, size_t l, size_t c, std::string tn = "Generic")
        : value(std::move(val)), lexeme(std::move(lex)), line(l), column(c), type_name(std::move(tn)) {}

    virtual ~Token() = default;

    size_t getLine() const { return line; }
    size_t getColumn() const { return column; }
    const std::string& getLexeme() const { return lexeme; }
    const std::string& getTypeName() const { return type_name; }

    template<typename T>
    requires std::same_as<T, double> || std::same_as<T, std::string> ||
             std::same_as<T, bool> || std::same_as<T, char>
    std::optional<T> getValue() const {
        return std::visit(overload {
            [](const T& v) -> std::optional<T> { return v; },
            [](auto const&) -> std::optional<T> { return std::nullopt; }
        }, value);
    }

    template<typename... Types>
    bool isOneOf() const {
        return std::visit([&](auto const& v) -> bool {
            using V = std::decay_t<decltype(v)>;
            return (std::is_same_v<V, Types> || ...);
        }, value);
    }

    template<typename Visitor>
    auto visit(Visitor&& visitor) const {
        return std::visit(std::forward<Visitor>(visitor), value);
    }

    void print(std::ostream& os) const {
        std::visit(overload {
            [&](std::monostate) { 
                os << type_name << " at " << line << ":" << column; 
            },
            [&](double d) { 
                os << "NUMBER(" << d << ") at " << line << ":" << column; 
            },
            [&](const std::string& s) { 
                os << "STRING(\"" << s << "\") at " << line << ":" << column; 
            },
            [&](bool b) { 
                os << "BOOLEAN(" << (b ? "true" : "false") << ") at " 
                   << line << ":" << column; 
            },
            [&](char c) { 
                os << "DELIMITER(" << c << ") at " << line << ":" << column; 
            }
        }, value);
    }

    template<typename T>
    bool is() const {
        return dynamic_cast<const T*>(this) != nullptr;
    }

    template<typename T>
    T* as() {
        return dynamic_cast<T*>(this);
    }

    template<typename T>
    const T* as() const {
        return dynamic_cast<const T*>(this);
    }

    virtual bool isNumber() const { return false; }
    virtual bool isString() const { return false; }
    virtual bool isBoolean() const { return false; }
    virtual bool isNil() const { return false; }
    virtual bool isOperator() const { return false; }
    virtual bool isKeyword() const { return false; }
    virtual bool isIdentifier() const { return false; }
    virtual bool isDelimiter() const { return false; }
    virtual bool isInvalid() const { return false; }
    virtual bool isEOF() const { return false; }
};

class InvalidToken : public Token {
    std::string errorMessage;
public:
    InvalidToken(std::string lex, std::string err, size_t l, size_t c)
        : Token(std::monostate{}, std::move(lex), l, c, "Invalid"), errorMessage(std::move(err)) {}

    const std::string& getErrorMessage() const { return errorMessage; }
    bool isInvalid() const override { return true; }
};

class NumberToken : public Token {
public:
    NumberToken(double v, std::string lex, size_t l, size_t c)
        : Token(v, std::move(lex), l, c, "Number") {}

    double getValue() const { return *Token::getValue<double>(); }
    bool isNumber() const override { return true; }
};

class StringToken : public Token {
public:
    StringToken(std::string v, std::string lex, size_t l, size_t c)
        : Token(std::string(v), std::move(lex), l, c, "String") {}

    std::string getValue() const { return *Token::getValue<std::string>(); }
    bool isString() const override { return true; }
};

class BooleanToken : public Token {
public:
    BooleanToken(bool v, std::string lex, size_t l, size_t c)
        : Token(v, std::move(lex), l, c, "Boolean") {}

    bool getValue() const { return *Token::getValue<bool>(); }
    bool isBoolean() const override { return true; }
};

class NilToken : public Token {
public:
    NilToken(size_t l, size_t c) : 
        Token(std::monostate{}, std::string("nil"), l, c, "Nil") {}

    bool isNil() const override { return true; }
};

class OperatorToken : public Token {
public:
    OperatorToken(std::string op, size_t l, size_t c) :
        Token(std::monostate{}, std::move(op), l, c, "Operator") {}

    std::string getOperator() const { return getLexeme(); }
    bool isOperator() const override { return true; }
    bool isArithmetic() const {
        static const std::unordered_set<std::string> ops = {"+","-","*","/","%","^"};
        return ops.find(getOperator()) != ops.end();
    }
    bool isComparison() const {
        static const std::unordered_set<std::string> ops = {"==","!=","<",">","<=",">="};
        return ops.find(getOperator()) != ops.end();
    }
    bool isAssignment() const {
        static const std::unordered_set<std::string> ops = {"=","+=","-=","*=","/=","%","%=","^=","^"};
        return ops.find(getOperator()) != ops.end();
    }
    bool isLogical() const {
        static const std::unordered_set<std::string> ops = {"and","or","not","&&","||"};
        return ops.find(getOperator()) != ops.end();
    }
};

class KeywordToken : public Token {
public:
    KeywordToken(std::string kw, size_t l, size_t c) :
        Token(std::string(kw), std::move(kw), l, c, "Keyword") {}

    std::string getKeyword() const { return getLexeme(); }
    bool isKeyword() const override { return true; }
};

class IdentifierToken : public Token {
public:
    IdentifierToken(std::string name, size_t l, size_t c) :
        Token(std::string(name), std::move(name), l, c, "Identifier") {}

    std::string getName() const { return getLexeme(); }
    bool isIdentifier() const override { return true; }
};

class DelimiterToken : public Token {
public:
    DelimiterToken(char d, size_t l, size_t c) :
        Token(char(d), std::string(1, d), l, c, "Delimiter") {}

    char getDelimiter() const { return getLexeme()[0]; }
    bool isDelimiter() const override { return true; }
};

class EOFToken : public Token {
public:
    EOFToken(size_t l, size_t c) :
        Token(std::monostate{}, std::string(""), l, c, "EOF") {}

    bool isEOF() const override { return true; }
};

template<typename T>
class TypedToken : public TokenBase<TypedToken<T>> {
private:
    T value;

public:
    template<typename U = T>
    TypedToken(U&& val, std::string lex, size_t l, size_t c)
        requires std::constructible_from<T, U>
        : TokenBase<TypedToken<T>>(l, c, std::move(lex)), 
          value(std::forward<U>(val)) {}

    const T& getValue() const { return value; }
    
    template<typename U = T>
    std::enable_if_t<Numeric<U>, std::string> getValueString() const {
        return std::to_string(value);
    }

    template<typename U = T>
    std::enable_if_t<StringLike<U>, std::string> getValueString() const {
        return "\"" + std::string(value) + "\"";
    }

    template<typename U = T>
    std::enable_if_t<std::is_same_v<U, bool>, std::string> getValueString() const {
        return value ? "true" : "false";
    }
};

class TokenFactory {
public:
    template<typename T, typename... Args>
    static std::unique_ptr<Token> create(T&& value, Args&&... args) {
        static_assert(sizeof...(args) >= 3, 
                     "Token requires at least lexeme, line, column");
        
        return std::make_unique<Token>(std::forward<T>(value), std::forward<Args>(args)...);
    }

    template<Numeric T>
    static std::unique_ptr<Token> createNumber(T value, 
                                               std::string lexeme, 
                                               size_t line, size_t col) {
        return std::make_unique<NumberToken>(static_cast<double>(value), std::move(lexeme), line, col);
    }

    template<StringLike T>
    static std::unique_ptr<Token> createString(T&& value,
                                               std::string lexeme,
                                               size_t line, size_t col) {
        return std::make_unique<StringToken>(std::string(std::forward<T>(value)), std::move(lexeme), line, col);
    }

    static std::unique_ptr<Token> createBoolean(bool value,
                                                std::string lexeme,
                                                size_t line, size_t col) {
        return std::make_unique<BooleanToken>(value, std::move(lexeme), line, col);
    }

    static std::unique_ptr<Token> createDelimiter(char delim,
                                                  size_t line, size_t col) {
        return std::make_unique<DelimiterToken>(delim, line, col);
    }

    static std::unique_ptr<Token> createIdentifier(std::string name,
                                                   size_t line, size_t col) {
        return std::make_unique<IdentifierToken>(std::move(name), line, col);
    }

    static std::unique_ptr<Token> createOperator(std::string op,
                                                 size_t line, size_t col) {
        return std::make_unique<OperatorToken>(std::move(op), line, col);
    }

    static std::unique_ptr<Token> createInvalid(std::string lexeme, 
                                                std::string err, size_t line, size_t col) {
        return std::make_unique<InvalidToken>(std::move(lexeme), std::move(err), line, col);
    }

    static std::unique_ptr<Token> createNil(size_t line, size_t col) {
        return std::make_unique<NilToken>(line, col);
    }

    static std::unique_ptr<Token> createEOF(size_t line, size_t col) {
        return std::make_unique<EOFToken>(line, col);
    }

    static std::unique_ptr<Token> createKeyword(std::string keyword,
                                                size_t line, size_t col) {
        return std::make_unique<KeywordToken>(std::move(keyword), line, col);
    }
};

template<Container C>
class TokenCollection {
private:
    C tokens;
    size_t current = 0;

public:
    explicit TokenCollection(C container) : tokens(std::move(container)) {}

    template<typename... TokenTypes>
    static TokenCollection fromTokens(TokenTypes&&... tokens) {
        C container;
        if constexpr (requires { container.reserve(sizeof...(tokens)); }) {
            container.reserve(sizeof...(tokens));
        }
        
        (container.push_back(std::forward<TokenTypes>(tokens)), ...);
        return TokenCollection(std::move(container));
    }

    auto& operator[](size_t index) const {
        return tokens[index];
    }

    size_t size() const { return tokens.size(); }
    bool empty() const { return tokens.empty(); }

    auto begin() const { return tokens.begin(); }
    auto end() const { return tokens.end(); }

    template<typename... Types>
    bool currentTokenIsOneOf() const {
        if (current >= tokens.size()) return false;
        
        return tokens[current]->template isOneOf<Types...>();
    }

    void advance() { if (current < tokens.size()) ++current; }
    bool atEnd() const { return current >= tokens.size(); }
};

template<typename Token>
struct is_literal_token : std::false_type {};

template<>
struct is_literal_token<TypedToken<double>> : std::true_type {};

template<>
struct is_literal_token<TypedToken<std::string>> : std::true_type {};

template<>
struct is_literal_token<TypedToken<bool>> : std::true_type {};

template<typename T>
constexpr bool is_literal_token_v = is_literal_token<T>::value;

template<typename T1, typename T2>
using token_comparison_t = decltype(std::declval<T1>().getLexeme() == 
                                  std::declval<T2>().getLexeme());

template<typename T1, typename T2>
constexpr bool tokens_comparable_v = ::is_detected_v<token_comparison_t, T1, T2>;

inline std::ostream& operator<<(std::ostream& os, const Token& token) {
    token.print(os);
    return os;
}