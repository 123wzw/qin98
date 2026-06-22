#include "lexer.h"
#include <cctype>
#include <unordered_map>

namespace miniscript {

static const std::unordered_map<std::string, TokenType> keywords = {
    {"let", TokenType::LET},
    {"if", TokenType::IF},
    {"else", TokenType::ELSE},
    {"while", TokenType::WHILE},
    {"print", TokenType::PRINT},
    {"fun", TokenType::FUN},
    {"return", TokenType::RETURN},
    {"true", TokenType::TRUE},
    {"false", TokenType::FALSE},
    {"null", TokenType::NULL_},
};

const char* tokenTypeToString(TokenType type) {
    switch (type) {
        case TokenType::LEFT_PAREN: return "LEFT_PAREN";
        case TokenType::RIGHT_PAREN: return "RIGHT_PAREN";
        case TokenType::LEFT_BRACE: return "LEFT_BRACE";
        case TokenType::RIGHT_BRACE: return "RIGHT_BRACE";
        case TokenType::COMMA: return "COMMA";
        case TokenType::SEMICOLON: return "SEMICOLON";
        case TokenType::PLUS: return "PLUS";
        case TokenType::MINUS: return "MINUS";
        case TokenType::STAR: return "STAR";
        case TokenType::SLASH: return "SLASH";
        case TokenType::BANG: return "BANG";
        case TokenType::EQUAL: return "EQUAL";
        case TokenType::EQUAL_EQUAL: return "EQUAL_EQUAL";
        case TokenType::BANG_EQUAL: return "BANG_EQUAL";
        case TokenType::LESS: return "LESS";
        case TokenType::LESS_EQUAL: return "LESS_EQUAL";
        case TokenType::GREATER: return "GREATER";
        case TokenType::GREATER_EQUAL: return "GREATER_EQUAL";
        case TokenType::AND_AND: return "AND_AND";
        case TokenType::OR_OR: return "OR_OR";
        case TokenType::IDENT: return "IDENT";
        case TokenType::NUMBER: return "NUMBER";
        case TokenType::STRING: return "STRING";
        case TokenType::LET: return "LET";
        case TokenType::IF: return "IF";
        case TokenType::ELSE: return "ELSE";
        case TokenType::WHILE: return "WHILE";
        case TokenType::PRINT: return "PRINT";
        case TokenType::FUN: return "FUN";
        case TokenType::RETURN: return "RETURN";
        case TokenType::TRUE: return "TRUE";
        case TokenType::FALSE: return "FALSE";
        case TokenType::NULL_: return "NULL_";
        case TokenType::END_OF_FILE: return "END_OF_FILE";
        case TokenType::ERROR: return "ERROR";
    }
    return "UNKNOWN";
}

Lexer::Lexer(std::string source)
    : source_(std::move(source)), pos_(0), start_(0), line_(1) {}

std::vector<Token> Lexer::tokenize() {
    std::vector<Token> tokens;
    while (!isAtEnd()) {
        start_ = pos_;
        char c = advance();

        switch (c) {
            case '(': tokens.push_back(makeToken(TokenType::LEFT_PAREN)); break;
            case ')': tokens.push_back(makeToken(TokenType::RIGHT_PAREN)); break;
            case '{': tokens.push_back(makeToken(TokenType::LEFT_BRACE)); break;
            case '}': tokens.push_back(makeToken(TokenType::RIGHT_BRACE)); break;
            case ',': tokens.push_back(makeToken(TokenType::COMMA)); break;
            case ';': tokens.push_back(makeToken(TokenType::SEMICOLON)); break;
            case '+': tokens.push_back(makeToken(TokenType::PLUS)); break;
            case '-': tokens.push_back(makeToken(TokenType::MINUS)); break;
            case '*': tokens.push_back(makeToken(TokenType::STAR)); break;
            case '/':
                if (match('/')) {
                    skipComment();
                } else {
                    tokens.push_back(makeToken(TokenType::SLASH));
                }
                break;
            case '!':
                tokens.push_back(makeToken(match('=') ? TokenType::BANG_EQUAL : TokenType::BANG));
                break;
            case '=':
                tokens.push_back(makeToken(match('=') ? TokenType::EQUAL_EQUAL : TokenType::EQUAL));
                break;
            case '<':
                tokens.push_back(makeToken(match('=') ? TokenType::LESS_EQUAL : TokenType::LESS));
                break;
            case '>':
                tokens.push_back(makeToken(match('=') ? TokenType::GREATER_EQUAL : TokenType::GREATER));
                break;
            case '&':
                if (match('&')) {
                    tokens.push_back(makeToken(TokenType::AND_AND));
                } else {
                    tokens.push_back(errorToken("Unexpected character '&'"));
                }
                break;
            case '|':
                if (match('|')) {
                    tokens.push_back(makeToken(TokenType::OR_OR));
                } else {
                    tokens.push_back(errorToken("Unexpected character '|'"));
                }
                break;
            case ' ':
            case '\t':
            case '\r':
                break;
            case '\n':
                line_++;
                break;
            case '"':
                tokens.push_back(makeString());
                break;
            default:
                if (std::isdigit(c)) {
                    tokens.push_back(makeNumber());
                } else if (std::isalpha(c) || c == '_') {
                    tokens.push_back(makeIdent());
                } else {
                    tokens.push_back(errorToken("Unexpected character"));
                }
                break;
        }
    }
    tokens.emplace_back(TokenType::END_OF_FILE, "", line_);
    return tokens;
}

char Lexer::peek() {
    if (isAtEnd()) return '\0';
    return source_[pos_];
}

char Lexer::peekNext() {
    if (pos_ + 1 >= source_.size()) return '\0';
    return source_[pos_ + 1];
}

char Lexer::advance() {
    return source_[pos_++];
}

bool Lexer::match(char expected) {
    if (isAtEnd()) return false;
    if (source_[pos_] != expected) return false;
    pos_++;
    return true;
}

bool Lexer::isAtEnd() {
    return pos_ >= source_.size();
}

void Lexer::skipComment() {
    while (peek() != '\n' && !isAtEnd()) {
        advance();
    }
}

Token Lexer::makeToken(TokenType type) {
    std::string lexeme = source_.substr(start_, pos_ - start_);
    return Token(type, std::move(lexeme), line_);
}

Token Lexer::makeNumber() {
    while (std::isdigit(peek())) {
        advance();
    }
    if (peek() == '.' && std::isdigit(peekNext())) {
        advance();
        while (std::isdigit(peek())) {
            advance();
        }
    }
    std::string lexeme = source_.substr(start_, pos_ - start_);
    double value = std::stod(lexeme);
    return Token(TokenType::NUMBER, std::move(lexeme), value, line_);
}

Token Lexer::makeString() {
    while (peek() != '"' && !isAtEnd()) {
        if (peek() == '\n') line_++;
        advance();
    }
    if (isAtEnd()) {
        return errorToken("Unterminated string");
    }
    advance();
    std::string value = source_.substr(start_ + 1, pos_ - start_ - 2);
    return Token(TokenType::STRING, std::move(value), line_);
}

Token Lexer::makeIdent() {
    while (std::isalnum(peek()) || peek() == '_') {
        advance();
    }
    std::string lexeme = source_.substr(start_, pos_ - start_);
    auto it = keywords.find(lexeme);
    if (it != keywords.end()) {
        return Token(it->second, std::move(lexeme), line_);
    }
    return Token(TokenType::IDENT, std::move(lexeme), line_);
}

Token Lexer::errorToken(const std::string& message) {
    return Token(TokenType::ERROR, message, line_);
}

}
