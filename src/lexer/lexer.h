#ifndef MINISCRIPT_LEXER_H
#define MINISCRIPT_LEXER_H

#include <string>
#include <vector>
#include "token.h"

namespace miniscript {

class Lexer {
public:
    explicit Lexer(std::string source);
    std::vector<Token> tokenize();

private:
    std::string source_;
    size_t pos_;
    size_t start_;
    int line_;

    char peek();
    char peekNext();
    char advance();
    bool match(char expected);
    bool isAtEnd();

    void skipWhitespace();
    void skipComment();

    Token makeToken(TokenType type);
    Token makeNumber();
    Token makeString();
    Token makeIdent();
    Token errorToken(const std::string& message);
};

}

#endif
