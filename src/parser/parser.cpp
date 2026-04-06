#include "parser.hpp"

template<typename TokenPtr>
auto is_token_type(const TokenPtr& token, const std::string& type)
    -> std::enable_if_t<requires { token->getTypeName(); }, bool> {
    return token && token->getTypeName() == type;
}

template<typename TokenPtr, typename ValueType>
auto token_has_lexeme(const TokenPtr& token, ValueType&& lexeme)
    -> std::enable_if_t<requires { token->getLexeme(); }, bool> {
    if (!token) return false;
    if constexpr (std::is_same_v<std::decay_t<ValueType>, char>) {
        return token->getLexeme() == std::string(1, std::forward<ValueType>(lexeme));
    } else {
        return token->getLexeme() == std::string(std::forward<ValueType>(lexeme));
    }
}

template<typename TokenPtr, typename... Values>
bool token_matches_any(const TokenPtr& token, Values&&... values) {
    if (!token) return false;
    return ((token_has_lexeme(token, std::forward<Values>(values))) || ...);
}

template<typename Derived>
ParserBase<Derived>::ParserBase(std::vector<std::unique_ptr<Token>> toks)
    : tokens(std::move(toks)) {}

template<typename Derived>
bool ParserBase<Derived>::isAtEnd() const {
    return current >= tokens.size();
}

template<typename Derived>
Token* ParserBase<Derived>::peek(size_t offset) const {
    if (current + offset >= tokens.size()) return nullptr;
    return tokens[current + offset].get();
}

template<typename Derived>
Token* ParserBase<Derived>::previous() const {
    if (current == 0) return nullptr;
    return tokens[current - 1].get();
}

template<typename Derived>
Token* ParserBase<Derived>::advance() {
    if (!isAtEnd()) current++;
    return previous();
}

template<typename Derived>
template<typename... Types>
bool ParserBase<Derived>::check() const {
    auto* token = peek();
    if (!token) return false;
    return token->template isOneOf<Types...>();
}

template<typename Derived>
template<typename... Values>
bool ParserBase<Derived>::checkLexeme(Values&&... values) const {
    return token_matches_any(peek(), std::forward<Values>(values)...);
}

template<typename Derived>
template<typename ExpectedType, typename... Args>
Token* ParserBase<Derived>::consume(Args&&... args) {
    auto* token = peek();
    if (!token) {
        throw_with_args<ParseError>("Unexpected end of input, expected ", args...);
    }

    bool matches = false;
    if constexpr (sizeof...(args) > 0) {
        matches = token_matches_any(token, std::forward<Args>(args)...);
    } else {
        matches = token->template getValue<ExpectedType>().has_value();
    }
    if (!matches) {
        throw_with_args<ParseError>("Expected ", args..., " but got ", token->getLexeme());
    }
    return advance();
}

template<typename Derived>
void ParserBase<Derived>::synchronize() {
    advance();
    while (!isAtEnd()) {
        if (auto* prev = previous(); prev && prev->getLexeme() == ";") {
            return;
        }
        if (token_matches_any(peek(), "if", "for", "while", "function",
                             "return", "break", "continue", "type")) {
            return;
        }
        advance();
    }
}

Parser::Parser(std::vector<std::unique_ptr<Token>> tokens)
    : ParserBase<Parser>(std::move(tokens)) {}

std::unique_ptr<class Program> Parser::parseProgram() {
    std::vector<std::unique_ptr<Statement>> statements;
    while (!isAtEnd() && !is_token_type(peek(), "EOF")) {
        try {
            if (auto stmt = parseStatement()) {
                statements.push_back(std::move(stmt));
            } else {
                break;
            }
        } catch (const ParseError& e) {
            std::cerr << "Parse error: " << e.what() << std::endl;
            synchronize();
        }
    }
    
    return std::make_unique<Program>(std::move(statements));
}

std::unique_ptr<Statement> Parser::parseStatement() {
    while (checkLexeme(";")) {
        advance();
        if (isAtEnd()) return nullptr;
    }

    using StatementParser = std::function<std::unique_ptr<Statement>()>;
    const std::unordered_map<std::string, StatementParser> statement_parsers = {
        {"if", [this] { return parseIfStatement(); }},
        {"while", [this] { return whileStatement(); }},
        {"for", [this] { return forStatement(); }},
        {"return", [this] { return returnStatement(); }},
        {"break", [this] { return breakStatement(); }},
        {"continue", [this] { return continueStatement(); }},
        {"type", [this] { return typeDefinition(); }}
    };

    if (auto* token = peek()) {
        if (auto it = statement_parsers.find(token->getLexeme());
            it != statement_parsers.end()) {
            return it->second();
        }
    }
    if (auto* tok = peek()) {
        if (tok->getTypeName() == "Identifier" && current + 3 < tokens.size()) {
            auto* dot = tokens[current + 1].get();
            auto* field = tokens[current + 2].get();
            auto* op = tokens[current + 3].get();
            if (dot && dot->getLexeme() == "." && field 
                && field->getTypeName() == "Identifier" && op 
                && token_matches_any(op, "=", "+=", "-=", "*=", "/=", "%=", "^=")) {
                auto* idtok = consume<std::string>();
                consume<char>('.');
                auto* fieldtok = consume<std::string>();
                auto* optok = advance();
                std::string opstr = optok->getLexeme();
                auto val = parseExpression();
                if (!val) {
                    throw ParseError("Expected expression after assignment operator");
                }
                return std::make_unique<MemberAssignment>(std::make_unique<Identifier>(idtok->getLexeme()), fieldtok->getLexeme(), opstr, std::move(val));
            }
        }
    }
    if (isAssignment()) {
        return assignmentStatement();
    }
    return expressionStatement();
}

template<typename T>
std::enable_if_t<std::is_void_v<T>, bool> Parser::isAssignment() const {
    auto* tok = peek();
    if (!tok) return false;
    if (tok->getTypeName() != "Identifier") return false;
    if (current + 1 < tokens.size()) {
        auto* next = tokens[current + 1].get();
        return token_matches_any(next, "=", "+=", "-=", "*=", "/=", "%=", "^=");
    }
    return false;
}

std::unique_ptr<Expression> Parser::parseExpression(int minPrec) {
    auto left = unary();
    if (!left) return nullptr;
    while (true) {
        auto* token = peek();
        if (!token || !isBinaryOperator(token->getLexeme())) break;
        int prec = getOperatorPrecedence(token->getLexeme());
        if (prec < minPrec) break;

        std::string op = token->getLexeme();
        advance();
        auto right = parseExpression(prec + 1);
        if (!right) {
            throw ParseError("Expected expression after binary operator");
        }
        left = ASTFactory::createBinaryOp(std::move(left), std::move(op), std::move(right));
    }
    return left;
}

std::unique_ptr<Expression> Parser::parsePrimary() {
    auto* token = peek();
    if (!token) return nullptr;
    return token->visit(overload {[this](double) -> std::unique_ptr<Expression> {
            auto* numToken = advance();
            return ASTFactory::createNumber(numToken->getValue<double>().value());
        },
        [this](const std::string&) -> std::unique_ptr<Expression> {
            auto* token = peek();
            if (!token) return nullptr;
            if (token->getTypeName() == "String") {
                auto* strToken = advance();
                return ASTFactory::createString(strToken->getValue<std::string>().value());
            }
            if (token->getTypeName() == "Identifier") {
                auto* idToken = advance();
                return std::make_unique<Identifier>(idToken->getLexeme());
            }
            if (token->getTypeName() == "Keyword" && token->getLexeme() == "function") {
                return functionLiteral();
            }
            return nullptr;
        },
        [this](bool) -> std::unique_ptr<Expression> {
            auto* boolToken = advance();
            return ASTFactory::createBoolean(boolToken->getValue<bool>().value());
        },
        [this](char c) -> std::unique_ptr<Expression> {
            if (c == '(') {
                advance();
                auto expr = parseExpression();
                consume<char>(')');
                return expr;
            } else if (c == '[') {
                return listLiteral();
            }
            return nullptr;
        },
        [this](std::monostate) -> std::unique_ptr<Expression> {
            auto* token = peek();
            if (token->getLexeme() == "nil") {
                advance();
                return ASTFactory::createNil();
            } else if (token->getLexeme() == "function") {
                return functionLiteral();
            }
            return nullptr;
        }
    });
}

constexpr int Parser::getOperatorPrecedence(const std::string_view op) {
    if (op == "or" || op == "||") return 1;
    if (op == "and" || op == "&&") return 2;
    if (op == "==" || op == "!=") return 3;
    if (op == "<" || op == ">" || op == "<=" || op == ">=") return 4;
    if (op == "+" || op == "-") return 5;
    if (op == "*" || op == "/" || op == "%") return 6;
    if (op == "^") return 7;
    return 0;
}

bool Parser::isBinaryOperator(const std::string& op) const {
    return getOperatorPrecedence(op) > 0;
}

template<typename... ExpectedTypes>
std::vector<std::unique_ptr<Expression>> Parser::parseArguments() {
    std::vector<std::unique_ptr<Expression>> args;
    if (!checkLexeme(")")) {
        do {
            if (auto arg = parseExpression()) {
                args.push_back(std::move(arg));
            }
            if (checkLexeme(",")) {
                advance();
            } else {
                break;
            }
        } while (!isAtEnd() && !checkLexeme(")"));
    }
    if constexpr (sizeof...(ExpectedTypes) > 0) {
        if (args.size() != sizeof...(ExpectedTypes)) {
            throw ParseError("Expected ", sizeof...(ExpectedTypes), " arguments, got ", args.size());
        }
    }
    return args;
}

std::unique_ptr<Statement> Parser::parseIfStatement(bool consumeEnd) {
    consume<std::string>("if");
    auto condition = parseExpression();
    if (!condition) {
        throw ParseError("Expected condition after 'if'");
    }

    consume<std::string>("then");
    auto thenBody = parseStatementBlock("else", "end");
    std::vector<std::unique_ptr<Statement>> elseBody;
    if (checkLexeme("else")) {
        advance();
        if (checkLexeme("if")) {
            elseBody.push_back(parseIfStatement(false));
        } else {
            elseBody = parseStatementBlock("end");
        }
    }

    if (consumeEnd) {
        consume<std::string>("end");
        if (checkLexeme("if")) advance();
    }
    return std::make_unique<IfStatement>(std::move(condition), std::move(thenBody), std::move(elseBody));
}

template<typename... Terminators>
std::vector<std::unique_ptr<Statement>> Parser::parseStatementBlock(Terminators&&... terminators) {
    std::vector<std::unique_ptr<Statement>> statements;
    while (!isAtEnd() && !token_matches_any(peek(), std::forward<Terminators>(terminators)...)) {
        if (auto stmt = parseStatement()) {
            statements.push_back(std::move(stmt));
        } else {
            break;
        }
    }
    return statements;
}

std::unique_ptr<Statement> Parser::assignmentStatement() {
    auto* identToken = consume<std::string>();
    std::string varName = identToken->getLexeme();
    auto* opToken = advance();
    std::string op = opToken->getLexeme();
    auto value = parseExpression();
    if (!value) {
        throw ParseError("Expected expression after assignment operator");
    }
    return std::make_unique<Assignment>(std::move(varName), std::move(op), std::move(value));
}

std::unique_ptr<Statement> Parser::expressionStatement() {
    auto expr = parseExpression();
    if (!expr) return nullptr;
    if (checkLexeme(";")) advance();
    return std::make_unique<ExpressionStatement>(std::move(expr));
}

std::unique_ptr<Expression> Parser::unary() {
    if (token_matches_any(peek(), "!", "not", "-", "+")) {
        std::string op = peek()->getLexeme();
        advance();
        auto operand = unary();
        if (!operand) {
            throw ParseError("Expected expression after unary operator");
        }
        return std::make_unique<UnaryOperation>(std::move(op), std::move(operand));
    }
    return postfix();
}

std::unique_ptr<Expression> Parser::postfix() {
    auto expr = parsePrimary();
    if (!expr) return nullptr;
    while (true) {
        if (checkLexeme("(")) {
            advance();
            auto args = parseArguments();
            consume<char>(')');
            expr = std::make_unique<FunctionCall>(std::move(expr), std::move(args));
            continue;
        }
        if (checkLexeme("[")) {
            advance();
            auto index = parseExpression();
            std::unique_ptr<Expression> endIndex = nullptr;
            bool isSlice = false;
            if (checkLexeme(":")) {
                advance();
                isSlice = true;
                if (!checkLexeme("]")) {
                    endIndex = parseExpression();
                }
            }
            consume<char>(']');
            expr = std::make_unique<IndexAccess>(std::move(expr), std::move(index), std::move(endIndex), isSlice);
            continue;
        }
        if (checkLexeme(".")) {
            advance();
            auto* idtok = consume<std::string>();
            expr = std::make_unique<MemberAccess>(std::move(expr), idtok->getLexeme());
            continue;
        }
        break;
    }
    return expr;
}

static bool isIdentifierToken(Token* t) {
    return t && t->getTypeName() == "Identifier";
}

std::unique_ptr<Expression> Parser::listLiteral() {
    consume<char>('[');
    std::vector<std::unique_ptr<Expression>> elements;
    if (!checkLexeme("]")) {
        do {
            if (auto elem = parseExpression()) {
                elements.push_back(std::move(elem));
            }
            if (checkLexeme(",")) {
                advance();
            } else {
                break;
            }
        } while (!isAtEnd() && !checkLexeme("]"));
    }
    consume<char>(']');
    return std::make_unique<ListLiteral>(std::move(elements));
}

std::unique_ptr<Expression> Parser::functionLiteral() {
    consume<std::string>("function");
    consume<char>('(');
    std::vector<std::string> parameters;
    if (!checkLexeme(")")) {
        do {
            auto* param = consume<std::string>();
            parameters.push_back(param->getLexeme());
            if (checkLexeme(",")) {
                advance();
            } else {
                break;
            }
        } while (!isAtEnd() && !checkLexeme(")"));
    }
    consume<char>(')');
    auto body = parseStatementBlock("end");
    consume<std::string>("end");
    if (checkLexeme("function")) {
        advance();
    }
    return std::make_unique<FunctionDefinition>(std::move(parameters), std::move(body));
}

std::unique_ptr<Statement> Parser::whileStatement() {
    consume<std::string>("while");
    auto condition = parseExpression();
    if (!condition) {
        throw ParseError("Expected condition after 'while'");
    }

    auto body = parseStatementBlock("end");
    consume<std::string>("end");
    if (checkLexeme("while")) {
        advance();
    }
    return std::make_unique<WhileStatement>(std::move(condition), std::move(body));
}

std::unique_ptr<Statement> Parser::forStatement() {
    consume<std::string>("for");
    auto* ident = consume<std::string>();
    std::string iterName = ident->getLexeme();
    consume<std::string>("in");
    auto iterable = parseExpression();
    if (!iterable) {
        throw ParseError("Expected iterable after 'in'");
    }

    auto body = parseStatementBlock("end");
    consume<std::string>("end");
    if (checkLexeme("for")) {
        advance();
    }
    return std::make_unique<ForStatement>(std::move(iterName), std::move(iterable), std::move(body));
}

std::unique_ptr<Statement> Parser::returnStatement() {
    consume<std::string>("return");
    std::unique_ptr<Expression> val = nullptr;
    if (!checkLexeme("end") && !checkLexeme(";") && !isAtEnd()) {
        val = parseExpression();
    }
    return std::make_unique<ReturnStatement>(std::move(val));
}

std::unique_ptr<Statement> Parser::breakStatement() {
    consume<std::string>("break");
    return std::make_unique<BreakStatement>();
}

std::unique_ptr<Statement> Parser::continueStatement() {
    consume<std::string>("continue");
    return std::make_unique<ContinueStatement>();
}


std::unique_ptr<Statement> Parser::typeDefinition() {
    consume<std::string>("type");
    auto* idtok = consume<std::string>();
    std::string typeName = idtok->getLexeme();
    std::vector<std::string> fields;
    if (checkLexeme("(")) {
        advance();
        if (!checkLexeme(")")) {
            do {
                auto* ft = consume<std::string>();
                fields.push_back(ft->getLexeme());
                if (checkLexeme(",")) advance(); else break;
            } while (!isAtEnd() && !checkLexeme(")"));
        }
        consume<char>(')');
    }
    if (!checkLexeme("end")) {
        auto body = parseStatementBlock("end");
        (void)body;
    }
    consume<std::string>("end");
    if (checkLexeme("type")) {
        advance();
    }
    return std::make_unique<TypeDefinition>(std::move(typeName), std::move(fields));
}

template<TokenContainer Container>
std::unique_ptr<Parser> createParser(Container&& tokens) {
    return std::make_unique<Parser>(std::forward<Container>(tokens));
}

template<typename Derived>
template<typename T>
auto ParserBase<Derived>::parse()
    -> std::unique_ptr<Program>
    requires Parsable<T> {
    return derived().parse();
}

template std::unique_ptr<Program> ParserBase<Parser>::parse<Parser>();