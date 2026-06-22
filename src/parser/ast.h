#ifndef MINISCRIPT_AST_H
#define MINISCRIPT_AST_H

#include <memory>
#include <string>
#include <vector>

namespace miniscript {

enum class ExprType {
    NUMBER,
    STRING,
    BOOL,
    NULL_,
    VARIABLE,
    BINARY,
    UNARY,
    ASSIGN,
    FUNCTION,
    CALL
};

enum class StmtType {
    EXPR,
    LET,
    IF,
    WHILE,
    PRINT,
    BLOCK,
    FUNCTION,
    RETURN
};

enum class BinaryOp {
    ADD,
    SUB,
    MUL,
    DIV,
    EQ,
    NEQ,
    LT,
    GT,
    LTE,
    GTE,
    AND,
    OR
};

enum class UnaryOp {
    NEG,
    NOT
};

struct Expr {
    ExprType type;
    virtual ~Expr() = default;
protected:
    explicit Expr(ExprType t) : type(t) {}
};

struct Stmt {
    StmtType type;
    virtual ~Stmt() = default;
protected:
    explicit Stmt(StmtType t) : type(t) {}
};

using ExprPtr = std::unique_ptr<Expr>;
using StmtPtr = std::unique_ptr<Stmt>;

struct NumberExpr : Expr {
    double value;
    explicit NumberExpr(double v) : Expr(ExprType::NUMBER), value(v) {}
};

struct StringExpr : Expr {
    std::string value;
    explicit StringExpr(std::string v) : Expr(ExprType::STRING), value(std::move(v)) {}
};

struct BoolExpr : Expr {
    bool value;
    explicit BoolExpr(bool v) : Expr(ExprType::BOOL), value(v) {}
};

struct NullExpr : Expr {
    NullExpr() : Expr(ExprType::NULL_) {}
};

struct VariableExpr : Expr {
    std::string name;
    explicit VariableExpr(std::string n) : Expr(ExprType::VARIABLE), name(std::move(n)) {}
};

struct BinaryExpr : Expr {
    BinaryOp op;
    ExprPtr left;
    ExprPtr right;
    BinaryExpr(BinaryOp o, ExprPtr l, ExprPtr r)
        : Expr(ExprType::BINARY), op(o), left(std::move(l)), right(std::move(r)) {}
};

struct UnaryExpr : Expr {
    UnaryOp op;
    ExprPtr operand;
    UnaryExpr(UnaryOp o, ExprPtr operand)
        : Expr(ExprType::UNARY), op(o), operand(std::move(operand)) {}
};

struct AssignExpr : Expr {
    std::string name;
    ExprPtr value;
    AssignExpr(std::string n, ExprPtr v)
        : Expr(ExprType::ASSIGN), name(std::move(n)), value(std::move(v)) {}
};

struct FunctionExpr : Expr {
    std::string name;
    std::vector<std::string> params;
    std::vector<StmtPtr> body;
    FunctionExpr(std::string n, std::vector<std::string> p, std::vector<StmtPtr> b)
        : Expr(ExprType::FUNCTION), name(std::move(n)), params(std::move(p)), body(std::move(b)) {}
};

struct CallExpr : Expr {
    ExprPtr callee;
    std::vector<ExprPtr> args;
    CallExpr(ExprPtr c, std::vector<ExprPtr> a)
        : Expr(ExprType::CALL), callee(std::move(c)), args(std::move(a)) {}
};

struct ExprStmt : Stmt {
    ExprPtr expr;
    explicit ExprStmt(ExprPtr e) : Stmt(StmtType::EXPR), expr(std::move(e)) {}
};

struct LetStmt : Stmt {
    std::string name;
    ExprPtr init;
    LetStmt(std::string n, ExprPtr i)
        : Stmt(StmtType::LET), name(std::move(n)), init(std::move(i)) {}
};

struct IfStmt : Stmt {
    ExprPtr condition;
    StmtPtr thenBranch;
    StmtPtr elseBranch;
    IfStmt(ExprPtr cond, StmtPtr thenBr, StmtPtr elseBr = nullptr)
        : Stmt(StmtType::IF), condition(std::move(cond)),
          thenBranch(std::move(thenBr)), elseBranch(std::move(elseBr)) {}
};

struct WhileStmt : Stmt {
    ExprPtr condition;
    StmtPtr body;
    WhileStmt(ExprPtr cond, StmtPtr b)
        : Stmt(StmtType::WHILE), condition(std::move(cond)), body(std::move(b)) {}
};

struct PrintStmt : Stmt {
    ExprPtr expr;
    explicit PrintStmt(ExprPtr e) : Stmt(StmtType::PRINT), expr(std::move(e)) {}
};

struct BlockStmt : Stmt {
    std::vector<StmtPtr> statements;
    BlockStmt() : Stmt(StmtType::BLOCK) {}
};

struct FunctionStmt : Stmt {
    std::string name;
    std::vector<std::string> params;
    std::vector<StmtPtr> body;
    FunctionStmt(std::string n, std::vector<std::string> p, std::vector<StmtPtr> b)
        : Stmt(StmtType::FUNCTION), name(std::move(n)), params(std::move(p)), body(std::move(b)) {}
};

struct ReturnStmt : Stmt {
    ExprPtr value;
    explicit ReturnStmt(ExprPtr v = nullptr) : Stmt(StmtType::RETURN), value(std::move(v)) {}
};

struct Program {
    std::vector<StmtPtr> statements;
};

}

#endif
