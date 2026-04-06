#include "lexer.hpp"

Lexer::Lexer(std::string source) : source(std::move(source)) {}

char Lexer::peek(size_t offset) const {
    if (current + offset >= source.size())
        return '\0';
    return source[current + offset];
}

char Lexer::advance() {
    if (isAtEnd())
        return '\0';
    char c = source[current++];
    if (c == '\n') {
        line++;
        column = 1;
    } else {
        column++;
    }
    return c;
}

bool Lexer::isAtEnd() const { return current >= source.size(); }

void Lexer::skipWhitespace() {
    while (!isAtEnd()) {
        char c = peek();
        if (c == ' ' || c == '\r' || c == '\t' || c == '\n') {
            advance();
        } else {
            break;
        }
    }
}

void Lexer::skipComment() {
    if (peek() == '/' && peek(1) == '/') {
        while (peek() != '\n' && !isAtEnd()) {
            advance();
        }
    }

    if (peek() == '/' && peek(1) == '*') {
        advance();
        advance();

        while (!isAtEnd()) {
            if (peek() == '*' && peek(1) == '/') {
                advance();
                advance();
                break;
            }
            advance();
        }
    }
}

bool Lexer::isDigit(char c) const { return c >= '0' && c <= '9'; }

bool Lexer::isAlpha(char c) const {
    return (c >= 'a' && c <= 'z') || (c >= 'A' && c <= 'Z') || c == '_';
}

bool Lexer::isAlphaNumeric(char c) const { return isAlpha(c) || isDigit(c); }

bool Lexer::isOperatorChar(char c) const {
    return c == '+' || c == '-' || c == '*' || c == '/' || c == '%' ||
           c == '^' || c == '=' || c == '<' || c == '>' || c == '!' ||
           c == '&' || c == '|';
}

bool Lexer::isKeyword(const std::string& text) const {
    static const std::unordered_set<std::string> keywords = {
        "if", "then", "else", "elseif", "end", "while", "do",
        "for", "in", "break", "continue", "function", "return", "type"};

    return keywords.find(text) != keywords.end();
}

std::unique_ptr<Token> Lexer::makeNumber() {
    size_t startPos = current;
    size_t startCol = column;

    while (isDigit(peek())) {
        advance();
    }

    if (peek() == '.' && isDigit(peek(1))) {
        advance();
        while (isDigit(peek())) {
            advance();
        }
    }

    if (peek() == 'e' || peek() == 'E') {
        advance();
        if (peek() == '+' || peek() == '-') {
            advance();
        }

		if (!isDigit(peek())) {
				std::string lexeme = source.substr(startPos, current - startPos);
				return TokenFactory::createInvalid(std::move(lexeme), std::string("malformed number"), line, startCol);
			}

        while (isDigit(peek())) {
            advance();
        }
    }

    std::string lexeme = source.substr(startPos, current - startPos);

	try {
	double value = std::stod(lexeme);
	return TokenFactory::createNumber(value, std::move(lexeme), line, startCol);
	} catch (const std::exception& e) {
	return TokenFactory::createInvalid(std::move(lexeme), std::string("malformed number"), line, startCol);
	}
}

std::unique_ptr<Token> Lexer::makeString() {
    size_t startCol = column;
    advance();
    std::string value;
    std::string lexeme = "\"";

    while (peek() != '"' && !isAtEnd()) {
        char c = peek();

        if (c == '\\') {
            advance();
            lexeme += '\\';

			if (isAtEnd()) {
				return TokenFactory::createInvalid(std::move(lexeme), std::string("malformed number"), line, startCol);
			}

            char escaped = advance();
            lexeme += escaped;

            switch (escaped) {
                case 'n':
                    value += '\n';
                    break;
                case 't':
                    value += '\t';
                    break;
                case 'r':
                    value += '\r';
                    break;
                case '\\':
                    value += '\\';
                    break;
                case '"':
                    value += '"';
                    break;
                case '0':
                    value += '\0';
                    break;
                default:
                    value += escaped;
                    break;
            }
        } else {
            char ch = advance();
            value += ch;
            lexeme += ch;
        }
    }

	if (isAtEnd()) {
	return TokenFactory::createInvalid(std::move(lexeme), std::string("invalid string literal"), line, startCol);
	}

    advance();
    lexeme += '"';

	return TokenFactory::createString(value, std::move(lexeme), line, startCol);
}

std::unique_ptr<Token> Lexer::makeIdentifier() {
    size_t startPos = current;
    size_t startCol = column;

    while (isAlphaNumeric(peek())) {
        advance();
    }

    std::string text = source.substr(startPos, current - startPos);

	if (text == "true") {
		return TokenFactory::createBoolean(true, std::move(text), line, startCol);
	}
	if (text == "false") {
		return TokenFactory::createBoolean(false, std::move(text), line, startCol);
	}

	if (text == "nil") {
	return TokenFactory::createNil(line, startCol);
	}

	if (text == "and" || text == "or" || text == "not") {
		return TokenFactory::createOperator(std::move(text), line, startCol);
	}

	if (isKeyword(text)) {
		return TokenFactory::createKeyword(std::move(text), line, startCol);
	}

	return TokenFactory::createIdentifier(std::move(text), line, startCol);
}

std::unique_ptr<Token> Lexer::makeOperator() {
    size_t startCol = column;
    char first = advance();

	switch (first) {
		case '=':
			if (peek() == '=') {
				advance();
				return TokenFactory::createOperator(std::string("=="), line, startCol);
			}
			break;

		case '!':
			if (peek() == '=') {
				advance();
				return TokenFactory::createOperator(std::string("!="), line, startCol);
			}
			break;

		case '<':
			if (peek() == '=') {
				advance();
				return TokenFactory::createOperator(std::string("<="), line, startCol);
			}
			break;

		case '>':
			if (peek() == '=') {
				advance();
				return TokenFactory::createOperator(std::string(">="), line, startCol);
			}
			break;

		case '&':
			if (peek() == '&') {
				advance();
				return TokenFactory::createOperator(std::string("&&"), line, startCol);
			}
			break;

		case '|':
			if (peek() == '|') {
				advance();
				return TokenFactory::createOperator(std::string("||"), line, startCol);
			}
			break;

		case '+':
			if (peek() == '=') {
				advance();
				return TokenFactory::createOperator(std::string("+="), line, startCol);
			}
			break;

		case '-':
			if (peek() == '=') {
				advance();
				return TokenFactory::createOperator(std::string("-="), line, startCol);
			}
			break;

		case '*':
			if (peek() == '=') {
				advance();
				return TokenFactory::createOperator(std::string("*="), line, startCol);
			} else if (peek() == '*') {
				advance();
				return TokenFactory::createOperator(std::string("**"), line, startCol);
			}
			break;

		case '/':
			if (peek() == '=') {
				advance();
				return TokenFactory::createOperator(std::string("/="), line, startCol);
			}
			break;

		case '%':
			if (peek() == '=') {
				advance();
				return TokenFactory::createOperator(std::string("%="), line, startCol);
			}
			break;

		case '^':
			if (peek() == '=') {
				advance();
				return TokenFactory::createOperator(std::string("^="), line, startCol);
			}
			break;
	}

	switch (first) {
		case '+':
		case '-':
		case '*':
		case '/':
		case '%':
		case '^':
		case '=':
		case '<':
		case '>':
		case '!':
		case '&':
		case '|':
			return TokenFactory::createOperator(std::string(1, first), line, startCol);

		default:
			return TokenFactory::createInvalid(std::string(1, first), std::string("invalid character"), line, startCol);
	}
}

std::unique_ptr<Token> Lexer::makeDelimiter() {
    size_t startCol = column;
    char c = advance();

	switch (c) {
		case '(':
		case ')':
		case '[':
		case ']':
		case '{':
		case '}':
		case ',':
		case ';':
		case ':':
		case '.':
			return TokenFactory::createDelimiter(c, line, startCol);

		default:
			return TokenFactory::createInvalid(std::string(1, c), std::string("invalid delimiter"), line, startCol);
	}
}

std::unique_ptr<Token> Lexer::nextToken() {
    while (!isAtEnd()) {
        skipWhitespace();
        if (isAtEnd())
            break;
        if (peek() == '/' && (peek(1) == '/' || peek(1) == '*')) {
            skipComment();
            continue;
        }

        break;
    }

	if (isAtEnd()) {
		return TokenFactory::createEOF(line, column);
	}

    char c = peek();

    if (isDigit(c)) {
        return makeNumber();
    }

    if (c == '"') {
        return makeString();
    }

    if (isAlpha(c)) {
        return makeIdentifier();
    }

    if (c == '(' || c == ')' || c == '[' || c == ']' || c == '{' || c == '}' ||
        c == ',' || c == ';' || c == ':' || c == '.') {
        return makeDelimiter();
    }

    if (isOperatorChar(c)) {
        return makeOperator();
    }

	size_t startCol = column;
	advance();
	return TokenFactory::createInvalid(std::string(1, c), std::string("invalid character"), line, startCol);
}

std::vector<std::unique_ptr<Token>> Lexer::tokenize() {
    std::vector<std::unique_ptr<Token>> tokens;

    while (!isAtEnd()) {
        try {
            auto token = nextToken();
            if (!token)
                break;

            tokens.push_back(std::move(token));
            if (tokens.back()->isEOF())
                break;

		} catch (const std::exception& e) {
			if (!isAtEnd())
				advance();
		}
	}

	if (tokens.empty() || !tokens.back()->isEOF()) {
		tokens.push_back(TokenFactory::createEOF(line, column));
	}

    return tokens;
}