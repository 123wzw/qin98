#ifndef MINISCRIPT_COMPILER_H
#define MINISCRIPT_COMPILER_H

#include <string>
#include <vector>
#include <stdexcept>
#include <memory>
#include "../parser/ast.h"
#include "bytecode.h"

namespace miniscript {

class CompileError : public std::runtime_error {
public:
    CompileError(const std::string& msg) : std::runtime_error(msg) {}
};

struct Local {
    std::string name;
    int depth;
    bool isCaptured;

    Local(std::string n, int d)
        : name(std::move(n)), depth(d), isCaptured(false) {}
};

struct UpvalueRef {
    uint8_t index;
    bool isLocal;

    UpvalueRef(uint8_t i, bool l) : index(i), isLocal(l) {}
};

class Compiler {
public:
    Compiler();
    std::shared_ptr<FunctionObj> compile(const Program& program);

private:
    Compiler(Compiler* enc, const std::string& fnName);

    Compiler* enclosing_;
    std::shared_ptr<FunctionObj> currentFn_;
    Chunk* chunk_;
    std::vector<Local> locals_;
    std::vector<UpvalueRef> upvalues_;
    int scopeDepth_;
    int currentLine_;

    std::shared_ptr<FunctionObj> compileFunction(
        const std::string& name,
        const std::vector<std::string>& params,
        const std::vector<StmtPtr>& body
    );

    void compileStmt(const StmtPtr& stmt);
    void compileExpr(const ExprPtr& expr);

    void compileLet(const LetStmt* stmt);
    void compileIf(const IfStmt* stmt);
    void compileWhile(const WhileStmt* stmt);
    void compilePrint(const PrintStmt* stmt);
    void compileBlock(const BlockStmt* stmt);
    void compileExprStmt(const ExprStmt* stmt);
    void compileFunctionStmt(const FunctionStmt* stmt);
    void compileReturnStmt(const ReturnStmt* stmt);

    void compileNumber(const NumberExpr* expr);
    void compileString(const StringExpr* expr);
    void compileBool(const BoolExpr* expr);
    void compileNull(const NullExpr* expr);
    void compileVariable(const VariableExpr* expr);
    void compileAssign(const AssignExpr* expr);
    void compileBinary(const BinaryExpr* expr);
    void compileUnary(const UnaryExpr* expr);
    void compileFunctionExpr(const FunctionExpr* expr);
    void compileCall(const CallExpr* expr);

    void beginScope();
    void endScope();
    int resolveLocal(const std::string& name);
    int resolveUpvalue(const std::string& name);
    int addUpvalue(uint8_t index, bool isLocal);
    int addLocal(const std::string& name);
    void declareVariable(const std::string& name);
    void markInitialized();

    void emitByte(uint8_t b);
    void emitOp(OpCode op);
    void emitBytes(uint8_t b1, uint8_t b2);
    void emitLoop(size_t loopStart);
    void emitU16(uint16_t value);
    void emitI16(int16_t value);

    size_t emitJump(OpCode op);
    void patchJump(size_t offsetPos);
    int16_t makeJumpOffset(size_t from, size_t to);
};

}

#endif
