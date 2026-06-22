#include "bytecode.h"
#include <sstream>
#include <iomanip>

namespace miniscript {

bool Value::isTruthy() const {
    switch (type) {
        case ValueType::NUMBER: return number != 0;
        case ValueType::STRING: return !str.empty();
        case ValueType::BOOL: return boolean;
        case ValueType::NULL_: return false;
        case ValueType::OBJ: return obj != nullptr;
    }
    return false;
}

std::string Value::toString() const {
    switch (type) {
        case ValueType::NUMBER: {
            std::ostringstream oss;
            oss << number;
            return oss.str();
        }
        case ValueType::STRING:
            return str;
        case ValueType::BOOL:
            return boolean ? "true" : "false";
        case ValueType::NULL_:
            return "null";
        case ValueType::OBJ: {
            if (!obj) return "null";
            switch (obj->type) {
                case ObjType::FUNCTION: {
                    auto fn = std::static_pointer_cast<FunctionObj>(obj);
                    if (fn->name.empty()) return "<fn>";
                    return "<fn " + fn->name + ">";
                }
                case ObjType::CLOSURE: {
                    auto cl = std::static_pointer_cast<ClosureObj>(obj);
                    if (cl->function->name.empty()) return "<fn>";
                    return "<fn " + cl->function->name + ">";
                }
                case ObjType::UPVALUE:
                    return "<upvalue>";
            }
            return "<obj>";
        }
    }
    return "null";
}

void Chunk::write(uint8_t byte, int line) {
    code.push_back(byte);
    lines.push_back(line);
}

void Chunk::writeOp(OpCode op, int line) {
    write(static_cast<uint8_t>(op), line);
}

uint16_t Chunk::addStringConstant(const std::string& s) {
    for (size_t i = 0; i < stringConstants.size(); i++) {
        if (stringConstants[i] == s) {
            return static_cast<uint16_t>(i);
        }
    }
    stringConstants.push_back(s);
    return static_cast<uint16_t>(stringConstants.size() - 1);
}

uint16_t Chunk::addObjectConstant(std::shared_ptr<Obj> obj) {
    for (size_t i = 0; i < objectConstants.size(); i++) {
        if (objectConstants[i].get() == obj.get()) {
            return static_cast<uint16_t>(i);
        }
    }
    objectConstants.push_back(obj);
    return static_cast<uint16_t>(objectConstants.size() - 1);
}

const char* opcodeToString(OpCode op) {
    switch (op) {
        case OpCode::PUSH_NUM: return "PUSH_NUM";
        case OpCode::PUSH_STR: return "PUSH_STR";
        case OpCode::PUSH_TRUE: return "PUSH_TRUE";
        case OpCode::PUSH_FALSE: return "PUSH_FALSE";
        case OpCode::PUSH_NULL: return "PUSH_NULL";
        case OpCode::LOAD: return "LOAD";
        case OpCode::STORE: return "STORE";
        case OpCode::GET_UPVALUE: return "GET_UPVALUE";
        case OpCode::SET_UPVALUE: return "SET_UPVALUE";
        case OpCode::ADD: return "ADD";
        case OpCode::SUB: return "SUB";
        case OpCode::MUL: return "MUL";
        case OpCode::DIV: return "DIV";
        case OpCode::NEG: return "NEG";
        case OpCode::EQ: return "EQ";
        case OpCode::NEQ: return "NEQ";
        case OpCode::LT: return "LT";
        case OpCode::GT: return "GT";
        case OpCode::LTE: return "LTE";
        case OpCode::GTE: return "GTE";
        case OpCode::NOT: return "NOT";
        case OpCode::JMP: return "JMP";
        case OpCode::JMP_IF_FALSE: return "JMP_IF_FALSE";
        case OpCode::CALL: return "CALL";
        case OpCode::CLOSURE: return "CLOSURE";
        case OpCode::RET: return "RET";
        case OpCode::CLOSE_UPVALUE: return "CLOSE_UPVALUE";
        case OpCode::PRINT: return "PRINT";
        case OpCode::POP: return "POP";
        case OpCode::HALT: return "HALT";
    }
    return "UNKNOWN";
}

}
