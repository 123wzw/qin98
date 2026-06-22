#ifndef MINISCRIPT_TOKEN_H
#define MINISCRIPT_TOKEN_H

#include <string>

namespace miniscript {

enum class TokenType {
    LEFT_PAREN,
    RIGHT_PAREN,
    LEFT_BRACE,
    RIGHT_BRACE,
    COMMA,
    SEMICOLON,

    PLUS,
    MINUS,
    STAR,
    SLASH,
    BANG,
    EQUAL,
    EQUAL_EQUAL,
    BANG_EQUAL,
    LESS,
    LESS_EQUAL,
    GREATER,
    GREATER_EQUAL,
    AND_AND,
    OR_OR,

    IDENT,
    NUMBER,
    STRING,

    LET,
    IF,
    ELSE,
    WHILE,
    PRINT,
    FUN,
    RETURN,
    TRUE,
    FALSE,
    NULL_,

    END_OF_FILE,
    ERROR
};

struct Token {
    TokenType type;
    std::string lexeme;
    double number;
    int line;

    Token() : type(TokenType::ERROR), number(0), line(0) {}
    Token(TokenType t, std::string lex, int l)
        : type(t), lexeme(std::move(lex)), number(0), line(l) {}
    Token(TokenType t, std::string lex, double num, int l)
        : type(t), lexeme(std::move(lex)), number(num), line(l) {}
};

const char* tokenTypeToString(TokenType type);

}

#endif
