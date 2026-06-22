#include "parser.h"
#include <memory>

namespace miniscript {

Parser::Parser(std::vector<Token> tokens)
    : tokens_(std::move(tokens)), pos_(0) {}

Program Parser::parse() {
    Program program;
    while (!isAtEnd()) {
        program.statements.push_back(statement());
    }
    return program;
}

Token& Parser::peek() {
    return tokens_[pos_];
}

Token& Parser::previous() {
    return tokens_[pos_ - 1];
}

Token& Parser::advance() {
    if (!isAtEnd()) pos_++;
    return previous();
}

bool Parser::check(TokenType type) {
    if (isAtEnd()) return false;
    return peek().type == type;
}

bool Parser::match(TokenType type) {
    if (check(type)) {
        advance();
        return true;
    }
    return false;
}

bool Parser::isAtEnd() {
    return peek().type == TokenType::END_OF_FILE;
}

Token& Parser::consume(TokenType type, const std::string& message) {
    if (check(type)) return advance();
    throw error(peek(), message);
}

StmtPtr Parser::statement() {
    if (match(TokenType::FUN)) return functionStatement();
    if (match(TokenType::RETURN)) return returnStatement();
    if (match(TokenType::LET)) return letStatement();
    if (match(TokenType::IF)) return ifStatement();
    if (match(TokenType::WHILE)) return whileStatement();
    if (match(TokenType::PRINT)) return printStatement();
    if (match(TokenType::LEFT_BRACE)) return blockStatement();
    return exprStatement();
}

static std::vector<StmtPtr> parseBlockBody(Parser* parser) {
    std::vector<StmtPtr> stmts;
    while (!parser->check(TokenType::RIGHT_BRACE) && !parser->isAtEnd()) {
        stmts.push_back(parser->statement());
    }
    parser->consume(TokenType::RIGHT_BRACE, "Expect '}' after block.");
    return stmts;
}

StmtPtr Parser::functionStatement() {
    Token& name = consume(TokenType::IDENT, "Expect function name.");
    consume(TokenType::LEFT_PAREN, "Expect '(' after function name.");
    std::vector<std::string> params;
    if (!check(TokenType::RIGHT_PAREN)) {
        do {
            if (params.size() >= 255) {
                error(peek(), "Can't have more than 255 parameters.");
            }
            Token& param = consume(TokenType::IDENT, "Expect parameter name.");
            params.push_back(param.lexeme);
        } while (match(TokenType::COMMA));
    }
    consume(TokenType::RIGHT_PAREN, "Expect ')' after parameters.");
    consume(TokenType::LEFT_BRACE, "Expect '{' before function body.");
    auto body = parseBlockBody(this);
    return std::make_unique<FunctionStmt>(name.lexeme, std::move(params), std::move(body));
}

StmtPtr Parser::returnStatement() {
    ExprPtr value = nullptr;
    if (!check(TokenType::SEMICOLON)) {
        value = expression();
    }
    consume(TokenType::SEMICOLON, "Expect ';' after return value.");
    return std::make_unique<ReturnStmt>(std::move(value));
}

StmtPtr Parser::exprStatement() {
    ExprPtr expr = expression();
    consume(TokenType::SEMICOLON, "Expect ';' after expression.");
    return std::make_unique<ExprStmt>(std::move(expr));
}

StmtPtr Parser::letStatement() {
    Token& name = consume(TokenType::IDENT, "Expect variable name.");
    ExprPtr init = nullptr;
    if (match(TokenType::EQUAL)) {
        init = expression();
    }
    consume(TokenType::SEMICOLON, "Expect ';' after variable declaration.");
    return std::make_unique<LetStmt>(name.lexeme, std::move(init));
}

StmtPtr Parser::ifStatement() {
    consume(TokenType::LEFT_PAREN, "Expect '(' after 'if'.");
    ExprPtr condition = expression();
    consume(TokenType::RIGHT_PAREN, "Expect ')' after if condition.");

    StmtPtr thenBranch = statement();
    StmtPtr elseBranch = nullptr;
    if (match(TokenType::ELSE)) {
        elseBranch = statement();
    }
    return std::make_unique<IfStmt>(std::move(condition), std::move(thenBranch), std::move(elseBranch));
}

StmtPtr Parser::whileStatement() {
    consume(TokenType::LEFT_PAREN, "Expect '(' after 'while'.");
    ExprPtr condition = expression();
    consume(TokenType::RIGHT_PAREN, "Expect ')' after while condition.");
    StmtPtr body = statement();
    return std::make_unique<WhileStmt>(std::move(condition), std::move(body));
}

StmtPtr Parser::printStatement() {
    consume(TokenType::LEFT_PAREN, "Expect '(' after 'print'.");
    ExprPtr expr = expression();
    consume(TokenType::RIGHT_PAREN, "Expect ')' after print argument.");
    consume(TokenType::SEMICOLON, "Expect ';' after print statement.");
    return std::make_unique<PrintStmt>(std::move(expr));
}

StmtPtr Parser::blockStatement() {
    auto block = std::make_unique<BlockStmt>();
    block->statements = parseBlockBody(this);
    return block;
}

ExprPtr Parser::expression() {
    return assignment();
}

ExprPtr Parser::assignment() {
    ExprPtr expr = logicOr();
    if (match(TokenType::EQUAL)) {
        ExprPtr value = assignment();
        if (expr->type == ExprType::VARIABLE) {
            VariableExpr* var = static_cast<VariableExpr*>(expr.get());
            return std::make_unique<AssignExpr>(var->name, std::move(value));
        }
        throw error(previous(), "Invalid assignment target.");
    }
    return expr;
}

ExprPtr Parser::logicOr() {
    ExprPtr expr = logicAnd();
    while (match(TokenType::OR_OR)) {
        ExprPtr right = logicAnd();
        expr = std::make_unique<BinaryExpr>(BinaryOp::OR, std::move(expr), std::move(right));
    }
    return expr;
}

ExprPtr Parser::logicAnd() {
    ExprPtr expr = equality();
    while (match(TokenType::AND_AND)) {
        ExprPtr right = equality();
        expr = std::make_unique<BinaryExpr>(BinaryOp::AND, std::move(expr), std::move(right));
    }
    return expr;
}

ExprPtr Parser::equality() {
    ExprPtr expr = comparison();
    while (match(TokenType::EQUAL_EQUAL) || match(TokenType::BANG_EQUAL)) {
        BinaryOp op = (previous().type == TokenType::EQUAL_EQUAL) ? BinaryOp::EQ : BinaryOp::NEQ;
        ExprPtr right = comparison();
        expr = std::make_unique<BinaryExpr>(op, std::move(expr), std::move(right));
    }
    return expr;
}

ExprPtr Parser::comparison() {
    ExprPtr expr = term();
    while (match(TokenType::LESS) || match(TokenType::LESS_EQUAL) ||
           match(TokenType::GREATER) || match(TokenType::GREATER_EQUAL)) {
        BinaryOp op;
        switch (previous().type) {
            case TokenType::LESS: op = BinaryOp::LT; break;
            case TokenType::LESS_EQUAL: op = BinaryOp::LTE; break;
            case TokenType::GREATER: op = BinaryOp::GT; break;
            default: op = BinaryOp::GTE; break;
        }
        ExprPtr right = term();
        expr = std::make_unique<BinaryExpr>(op, std::move(expr), std::move(right));
    }
    return expr;
}

ExprPtr Parser::term() {
    ExprPtr expr = factor();
    while (match(TokenType::PLUS) || match(TokenType::MINUS)) {
        BinaryOp op = (previous().type == TokenType::PLUS) ? BinaryOp::ADD : BinaryOp::SUB;
        ExprPtr right = factor();
        expr = std::make_unique<BinaryExpr>(op, std::move(expr), std::move(right));
    }
    return expr;
}

ExprPtr Parser::factor() {
    ExprPtr expr = unary();
    while (match(TokenType::STAR) || match(TokenType::SLASH)) {
        BinaryOp op = (previous().type == TokenType::STAR) ? BinaryOp::MUL : BinaryOp::DIV;
        ExprPtr right = unary();
        expr = std::make_unique<BinaryExpr>(op, std::move(expr), std::move(right));
    }
    return expr;
}

ExprPtr Parser::unary() {
    if (match(TokenType::BANG) || match(TokenType::MINUS)) {
        UnaryOp op = (previous().type == TokenType::BANG) ? UnaryOp::NOT : UnaryOp::NEG;
        ExprPtr operand = unary();
        return std::make_unique<UnaryExpr>(op, std::move(operand));
    }
    return call();
}

ExprPtr Parser::call() {
    ExprPtr expr = primary();
    while (true) {
        if (match(TokenType::LEFT_PAREN)) {
            expr = finishCall(std::move(expr));
        } else {
            break;
        }
    }
    return expr;
}

ExprPtr Parser::finishCall(ExprPtr callee) {
    std::vector<ExprPtr> args;
    if (!check(TokenType::RIGHT_PAREN)) {
        do {
            if (args.size() >= 255) {
                error(peek(), "Can't have more than 255 arguments.");
            }
            args.push_back(expression());
        } while (match(TokenType::COMMA));
    }
    consume(TokenType::RIGHT_PAREN, "Expect ')' after arguments.");
    return std::make_unique<CallExpr>(std::move(callee), std::move(args));
}

ExprPtr Parser::functionExpression() {
    std::string name;
    if (check(TokenType::IDENT)) {
        name = peek().lexeme;
        advance();
    }
    consume(TokenType::LEFT_PAREN, "Expect '(' after function name.");
    std::vector<std::string> params;
    if (!check(TokenType::RIGHT_PAREN)) {
        do {
            if (params.size() >= 255) {
                error(peek(), "Can't have more than 255 parameters.");
            }
            Token& param = consume(TokenType::IDENT, "Expect parameter name.");
            params.push_back(param.lexeme);
        } while (match(TokenType::COMMA));
    }
    consume(TokenType::RIGHT_PAREN, "Expect ')' after parameters.");
    consume(TokenType::LEFT_BRACE, "Expect '{' before function body.");
    auto body = parseBlockBody(this);
    return std::make_unique<FunctionExpr>(std::move(name), std::move(params), std::move(body));
}

ExprPtr Parser::primary() {
    if (match(TokenType::FUN)) {
        return functionExpression();
    }
    if (match(TokenType::NUMBER)) {
        return std::make_unique<NumberExpr>(previous().number);
    }
    if (match(TokenType::STRING)) {
        return std::make_unique<StringExpr>(previous().lexeme);
    }
    if (match(TokenType::TRUE)) {
        return std::make_unique<BoolExpr>(true);
    }
    if (match(TokenType::FALSE)) {
        return std::make_unique<BoolExpr>(false);
    }
    if (match(TokenType::NULL_)) {
        return std::make_unique<NullExpr>();
    }
    if (match(TokenType::IDENT)) {
        return std::make_unique<VariableExpr>(previous().lexeme);
    }
    if (match(TokenType::LEFT_PAREN)) {
        ExprPtr expr = expression();
        consume(TokenType::RIGHT_PAREN, "Expect ')' after expression.");
        return expr;
    }
    throw error(peek(), "Expect expression.");
}

ParseError Parser::error(Token& token, const std::string& message) {
    return ParseError(message, token.line);
}

}
