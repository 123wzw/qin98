#ifndef MINISCRIPT_PARSER_H
#define MINISCRIPT_PARSER_H

#include <vector>
#include <string>
#include <stdexcept>
#include "../lexer/token.h"
#include "ast.h"

namespace miniscript {

class ParseError : public std::runtime_error {
public:
    ParseError(const std::string& msg, int line)
        : std::runtime_error(msg), line_(line) {}
    int line() const { return line_; }
private:
    int line_;
};

class Parser {
public:
    explicit Parser(std::vector<Token> tokens);
    Program parse();

private:
    std::vector<Token> tokens_;
    size_t pos_;

    Token& peek();
    Token& previous();
    Token& advance();
    bool check(TokenType type);
    bool match(TokenType type);
    bool isAtEnd();

    Token& consume(TokenType type, const std::string& message);

    StmtPtr statement();
    StmtPtr exprStatement();
    StmtPtr letStatement();
    StmtPtr ifStatement();
    StmtPtr whileStatement();
    StmtPtr printStatement();
    StmtPtr blockStatement();
    StmtPtr functionStatement();
    StmtPtr returnStatement();

    ExprPtr expression();
    ExprPtr assignment();
    ExprPtr logicOr();
    ExprPtr logicAnd();
    ExprPtr equality();
    ExprPtr comparison();
    ExprPtr term();
    ExprPtr factor();
    ExprPtr unary();
    ExprPtr call();
    ExprPtr finishCall(ExprPtr callee);
    ExprPtr functionExpression();
    ExprPtr primary();

    ParseError error(Token& token, const std::string& message);
};

}

#endif
