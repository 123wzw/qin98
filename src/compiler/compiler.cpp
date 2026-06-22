#include "compiler.h"
#include <cstring>
#include <algorithm>

namespace miniscript {

Compiler::Compiler()
    : enclosing_(nullptr), scopeDepth_(0), currentLine_(1) {
    currentFn_ = std::make_shared<FunctionObj>("__main__");
    chunk_ = &currentFn_->chunk;
}

Compiler::Compiler(Compiler* enc, const std::string& fnName)
    : enclosing_(enc), scopeDepth_(0), currentLine_(1) {
    currentFn_ = std::make_shared<FunctionObj>(fnName);
    chunk_ = &currentFn_->chunk;
}

std::shared_ptr<FunctionObj> Compiler::compile(const Program& program) {
    for (const auto& stmt : program.statements) {
        compileStmt(stmt);
    }
    emitOp(OpCode::PUSH_NULL);
    emitOp(OpCode::RET);
    currentFn_->upvalueCount = static_cast<int>(upvalues_.size());
    return currentFn_;
}

std::shared_ptr<FunctionObj> Compiler::compileFunction(
    const std::string& name,
    const std::vector<std::string>& params,
    const std::vector<StmtPtr>& body
) {
    Compiler compiler(this, name);
    compiler.beginScope();

    for (const auto& param : params) {
        compiler.declareVariable(param);
        compiler.markInitialized();
    }
    compiler.currentFn_->arity = static_cast<int>(params.size());

    for (const auto& stmt : body) {
        compiler.compileStmt(stmt);
    }

    compiler.emitOp(OpCode::PUSH_NULL);
    compiler.emitOp(OpCode::RET);

    compiler.currentFn_->upvalueCount = static_cast<int>(compiler.upvalues_.size());
    return compiler.currentFn_;
}

void Compiler::beginScope() {
    scopeDepth_++;
}

void Compiler::endScope() {
    scopeDepth_--;
    while (!locals_.empty() && locals_.back().depth > scopeDepth_) {
        if (locals_.back().isCaptured) {
            emitOp(OpCode::CLOSE_UPVALUE);
        } else {
            emitOp(OpCode::POP);
        }
        locals_.pop_back();
    }
}

void Compiler::declareVariable(const std::string& name) {
    for (auto it = locals_.rbegin(); it != locals_.rend(); ++it) {
        if (it->depth != -1 && it->depth < scopeDepth_) break;
        if (it->name == name) {
            throw CompileError("Variable '" + name + "' already declared in this scope");
        }
    }
    locals_.emplace_back(name, -1);
}

void Compiler::markInitialized() {
    if (locals_.empty()) return;
    locals_.back().depth = scopeDepth_;
}

int Compiler::addLocal(const std::string& name) {
    declareVariable(name);
    markInitialized();
    return static_cast<int>(locals_.size()) - 1;
}

int Compiler::resolveLocal(const std::string& name) {
    for (int i = static_cast<int>(locals_.size()) - 1; i >= 0; i--) {
        if (locals_[i].name == name && locals_[i].depth != -1) {
            return i;
        }
    }
    return -1;
}

int Compiler::resolveUpvalue(const std::string& name) {
    if (!enclosing_) return -1;

    int localIdx = enclosing_->resolveLocal(name);
    if (localIdx != -1) {
        enclosing_->locals_[localIdx].isCaptured = true;
        return addUpvalue(static_cast<uint8_t>(localIdx), true);
    }

    int upvalueIdx = enclosing_->resolveUpvalue(name);
    if (upvalueIdx != -1) {
        return addUpvalue(static_cast<uint8_t>(upvalueIdx), false);
    }

    return -1;
}

int Compiler::addUpvalue(uint8_t index, bool isLocal) {
    for (int i = 0; i < static_cast<int>(upvalues_.size()); i++) {
        if (upvalues_[i].index == index && upvalues_[i].isLocal == isLocal) {
            return i;
        }
    }
    upvalues_.emplace_back(index, isLocal);
    return static_cast<int>(upvalues_.size()) - 1;
}

void Compiler::compileStmt(const StmtPtr& stmt) {
    switch (stmt->type) {
        case StmtType::LET:
            compileLet(static_cast<const LetStmt*>(stmt.get()));
            break;
        case StmtType::IF:
            compileIf(static_cast<const IfStmt*>(stmt.get()));
            break;
        case StmtType::WHILE:
            compileWhile(static_cast<const WhileStmt*>(stmt.get()));
            break;
        case StmtType::PRINT:
            compilePrint(static_cast<const PrintStmt*>(stmt.get()));
            break;
        case StmtType::BLOCK:
            compileBlock(static_cast<const BlockStmt*>(stmt.get()));
            break;
        case StmtType::EXPR:
            compileExprStmt(static_cast<const ExprStmt*>(stmt.get()));
            break;
        case StmtType::FUNCTION:
            compileFunctionStmt(static_cast<const FunctionStmt*>(stmt.get()));
            break;
        case StmtType::RETURN:
            compileReturnStmt(static_cast<const ReturnStmt*>(stmt.get()));
            break;
    }
}

void Compiler::compileExpr(const ExprPtr& expr) {
    switch (expr->type) {
        case ExprType::NUMBER:
            compileNumber(static_cast<const NumberExpr*>(expr.get()));
            break;
        case ExprType::STRING:
            compileString(static_cast<const StringExpr*>(expr.get()));
            break;
        case ExprType::BOOL:
            compileBool(static_cast<const BoolExpr*>(expr.get()));
            break;
        case ExprType::NULL_:
            compileNull(static_cast<const NullExpr*>(expr.get()));
            break;
        case ExprType::VARIABLE:
            compileVariable(static_cast<const VariableExpr*>(expr.get()));
            break;
        case ExprType::ASSIGN:
            compileAssign(static_cast<const AssignExpr*>(expr.get()));
            break;
        case ExprType::BINARY:
            compileBinary(static_cast<const BinaryExpr*>(expr.get()));
            break;
        case ExprType::UNARY:
            compileUnary(static_cast<const UnaryExpr*>(expr.get()));
            break;
        case ExprType::FUNCTION:
            compileFunctionExpr(static_cast<const FunctionExpr*>(expr.get()));
            break;
        case ExprType::CALL:
            compileCall(static_cast<const CallExpr*>(expr.get()));
            break;
    }
}

void Compiler::compileLet(const LetStmt* stmt) {
    declareVariable(stmt->name);
    if (stmt->init) {
        compileExpr(stmt->init);
    } else {
        emitOp(OpCode::PUSH_NULL);
    }
    markInitialized();
}

void Compiler::compileFunctionStmt(const FunctionStmt* stmt) {
    auto fn = compileFunction(stmt->name, stmt->params, stmt->body);

    uint16_t fnIdx = chunk_->addObjectConstant(fn);
    emitOp(OpCode::CLOSURE);
    emitU16(fnIdx);

    for (int i = 0; i < fn->upvalueCount; i++) {
        const auto& up = upvalues_[i];
        emitByte(static_cast<uint8_t>(up.isLocal ? 1 : 0));
        emitByte(up.index);
    }

    declareVariable(stmt->name);
    markInitialized();
}

void Compiler::compileReturnStmt(const ReturnStmt* stmt) {
    if (stmt->value) {
        compileExpr(stmt->value);
    } else {
        emitOp(OpCode::PUSH_NULL);
    }
    emitOp(OpCode::RET);
}

void Compiler::compileIf(const IfStmt* stmt) {
    compileExpr(stmt->condition);
    size_t thenJumpPos = emitJump(OpCode::JMP_IF_FALSE);
    emitOp(OpCode::POP);

    compileStmt(stmt->thenBranch);

    size_t elseJumpPos = emitJump(OpCode::JMP);
    patchJump(thenJumpPos);
    emitOp(OpCode::POP);

    if (stmt->elseBranch) {
        compileStmt(stmt->elseBranch);
    }
    patchJump(elseJumpPos);
}

void Compiler::compileWhile(const WhileStmt* stmt) {
    size_t loopStart = chunk_->size();

    compileExpr(stmt->condition);
    size_t exitJumpPos = emitJump(OpCode::JMP_IF_FALSE);
    emitOp(OpCode::POP);

    compileStmt(stmt->body);

    emitLoop(loopStart);

    patchJump(exitJumpPos);
    emitOp(OpCode::POP);
}

void Compiler::compilePrint(const PrintStmt* stmt) {
    compileExpr(stmt->expr);
    emitOp(OpCode::PRINT);
}

void Compiler::compileBlock(const BlockStmt* stmt) {
    beginScope();
    for (const auto& s : stmt->statements) {
        compileStmt(s);
    }
    endScope();
}

void Compiler::compileExprStmt(const ExprStmt* stmt) {
    compileExpr(stmt->expr);
    emitOp(OpCode::POP);
}

void Compiler::compileNumber(const NumberExpr* expr) {
    emitOp(OpCode::PUSH_NUM);
    uint64_t bits;
    double val = expr->value;
    std::memcpy(&bits, &val, sizeof(bits));
    for (int i = 0; i < 8; i++) {
        emitByte(static_cast<uint8_t>((bits >> (i * 8)) & 0xFF));
    }
}

void Compiler::compileString(const StringExpr* expr) {
    uint16_t idx = chunk_->addStringConstant(expr->value);
    emitOp(OpCode::PUSH_STR);
    emitU16(idx);
}

void Compiler::compileBool(const BoolExpr* expr) {
    emitOp(expr->value ? OpCode::PUSH_TRUE : OpCode::PUSH_FALSE);
}

void Compiler::compileNull(const NullExpr*) {
    emitOp(OpCode::PUSH_NULL);
}

void Compiler::compileVariable(const VariableExpr* expr) {
    int slot = resolveLocal(expr->name);
    if (slot != -1) {
        emitOp(OpCode::LOAD);
        emitU16(static_cast<uint16_t>(slot));
        return;
    }
    slot = resolveUpvalue(expr->name);
    if (slot != -1) {
        emitOp(OpCode::GET_UPVALUE);
        emitU16(static_cast<uint16_t>(slot));
        return;
    }
    throw CompileError("Undefined variable '" + expr->name + "'");
}

void Compiler::compileAssign(const AssignExpr* expr) {
    compileExpr(expr->value);
    int slot = resolveLocal(expr->name);
    if (slot != -1) {
        emitOp(OpCode::STORE);
        emitU16(static_cast<uint16_t>(slot));
        return;
    }
    slot = resolveUpvalue(expr->name);
    if (slot != -1) {
        emitOp(OpCode::SET_UPVALUE);
        emitU16(static_cast<uint16_t>(slot));
        return;
    }
    throw CompileError("Undefined variable '" + expr->name + "'");
}

void Compiler::compileBinary(const BinaryExpr* expr) {
    if (expr->op == BinaryOp::AND) {
        compileExpr(expr->left);
        size_t endJump = emitJump(OpCode::JMP_IF_FALSE);
        emitOp(OpCode::POP);
        compileExpr(expr->right);
        patchJump(endJump);
        return;
    }
    if (expr->op == BinaryOp::OR) {
        compileExpr(expr->left);
        size_t endJump = emitJump(OpCode::JMP_IF_FALSE);
        size_t skipRightJump = emitJump(OpCode::JMP);
        patchJump(endJump);
        emitOp(OpCode::POP);
        compileExpr(expr->right);
        patchJump(skipRightJump);
        return;
    }

    compileExpr(expr->left);
    compileExpr(expr->right);

    switch (expr->op) {
        case BinaryOp::ADD: emitOp(OpCode::ADD); break;
        case BinaryOp::SUB: emitOp(OpCode::SUB); break;
        case BinaryOp::MUL: emitOp(OpCode::MUL); break;
        case BinaryOp::DIV: emitOp(OpCode::DIV); break;
        case BinaryOp::EQ: emitOp(OpCode::EQ); break;
        case BinaryOp::NEQ: emitOp(OpCode::NEQ); break;
        case BinaryOp::LT: emitOp(OpCode::LT); break;
        case BinaryOp::GT: emitOp(OpCode::GT); break;
        case BinaryOp::LTE: emitOp(OpCode::LTE); break;
        case BinaryOp::GTE: emitOp(OpCode::GTE); break;
        default: break;
    }
}

void Compiler::compileUnary(const UnaryExpr* expr) {
    compileExpr(expr->operand);
    switch (expr->op) {
        case UnaryOp::NEG: emitOp(OpCode::NEG); break;
        case UnaryOp::NOT: emitOp(OpCode::NOT); break;
    }
}

void Compiler::compileFunctionExpr(const FunctionExpr* expr) {
    auto fn = compileFunction(expr->name, expr->params, expr->body);

    uint16_t fnIdx = chunk_->addObjectConstant(fn);
    emitOp(OpCode::CLOSURE);
    emitU16(fnIdx);

    int startIdx = static_cast<int>(upvalues_.size()) - fn->upvalueCount;
    for (int i = 0; i < fn->upvalueCount; i++) {
        const auto& up = upvalues_[startIdx + i];
        emitByte(static_cast<uint8_t>(up.isLocal ? 1 : 0));
        emitByte(up.index);
    }
}

void Compiler::compileCall(const CallExpr* expr) {
    compileExpr(expr->callee);
    for (const auto& arg : expr->args) {
        compileExpr(arg);
    }
    emitOp(OpCode::CALL);
    emitByte(static_cast<uint8_t>(expr->args.size()));
}

void Compiler::emitByte(uint8_t b) {
    chunk_->write(b, currentLine_);
}

void Compiler::emitOp(OpCode op) {
    chunk_->writeOp(op, currentLine_);
}

void Compiler::emitBytes(uint8_t b1, uint8_t b2) {
    emitByte(b1);
    emitByte(b2);
}

void Compiler::emitLoop(size_t loopStart) {
    emitOp(OpCode::JMP);
    int16_t offset = makeJumpOffset(chunk_->size() + 3, loopStart);
    emitI16(offset);
}

void Compiler::emitU16(uint16_t value) {
    emitByte(static_cast<uint8_t>(value & 0xFF));
    emitByte(static_cast<uint8_t>((value >> 8) & 0xFF));
}

void Compiler::emitI16(int16_t value) {
    uint16_t u;
    std::memcpy(&u, &value, sizeof(u));
    emitU16(u);
}

size_t Compiler::emitJump(OpCode op) {
    emitOp(op);
    size_t pos = chunk_->size();
    emitU16(0xFFFF);
    return pos;
}

void Compiler::patchJump(size_t offsetPos) {
    size_t target = chunk_->size();
    int16_t offset = makeJumpOffset(target, offsetPos + 2);
    uint16_t u;
    std::memcpy(&u, &offset, sizeof(u));
    chunk_->code[offsetPos] = static_cast<uint8_t>(u & 0xFF);
    chunk_->code[offsetPos + 1] = static_cast<uint8_t>((u >> 8) & 0xFF);
}

int16_t Compiler::makeJumpOffset(size_t from, size_t to) {
    return static_cast<int16_t>(static_cast<int32_t>(to) - static_cast<int32_t>(from));
}

}
