#include "vm.h"
#include <cstring>
#include <iomanip>

namespace miniscript {

VM::VM() : openUpvalues_(nullptr), debug_(false) {}

const uint8_t*& VM::ip() {
    return frames_.back().ip;
}

std::shared_ptr<ClosureObj> VM::currentClosure() {
    return frames_.back().closure;
}

Chunk& VM::currentChunk() {
    return currentClosure()->function->chunk;
}

void VM::interpret(std::shared_ptr<FunctionObj> mainFn, bool debug) {
    debug_ = debug;
    resetStack();
    openUpvalues_ = nullptr;

    auto mainClosure = std::make_shared<ClosureObj>(mainFn);
    push(Value::makeObj(mainClosure));
    call(mainClosure, 0);

    while (true) {
        if (debug_) {
            debugPrint();
        }

        OpCode op = static_cast<OpCode>(readByte());

        switch (op) {
            case OpCode::PUSH_NUM: {
                Value val = readNumber();
                push(val);
                break;
            }
            case OpCode::PUSH_STR: {
                uint16_t idx = readU16();
                if (idx >= currentChunk().stringConstants.size()) {
                    runtimeError("String constant index out of bounds");
                }
                push(Value::makeString(currentChunk().stringConstants[idx]));
                break;
            }
            case OpCode::PUSH_TRUE:
                push(Value::makeBool(true));
                break;
            case OpCode::PUSH_FALSE:
                push(Value::makeBool(false));
                break;
            case OpCode::PUSH_NULL:
                push(Value::makeNull());
                break;

            case OpCode::LOAD: {
                uint16_t slot = readU16();
                push(frames_.back().slots[slot]);
                break;
            }
            case OpCode::STORE: {
                uint16_t slot = readU16();
                frames_.back().slots[slot] = pop();
                break;
            }
            case OpCode::GET_UPVALUE: {
                uint16_t slot = readU16();
                auto& up = currentClosure()->upvalues[slot];
                push(*up->location);
                break;
            }
            case OpCode::SET_UPVALUE: {
                uint16_t slot = readU16();
                auto& up = currentClosure()->upvalues[slot];
                *up->location = pop();
                break;
            }

            case OpCode::ADD: {
                Value b = pop();
                Value a = pop();
                if (a.type == ValueType::NUMBER && b.type == ValueType::NUMBER) {
                    push(Value::makeNumber(a.number + b.number));
                } else if (a.type == ValueType::STRING || b.type == ValueType::STRING) {
                    push(Value::makeString(a.toString() + b.toString()));
                } else {
                    runtimeError("Operands must be numbers or strings for '+'");
                }
                break;
            }
            case OpCode::SUB: {
                Value b = pop();
                Value a = pop();
                if (a.type != ValueType::NUMBER || b.type != ValueType::NUMBER) {
                    runtimeError("Operands must be numbers for '-'");
                }
                push(Value::makeNumber(a.number - b.number));
                break;
            }
            case OpCode::MUL: {
                Value b = pop();
                Value a = pop();
                if (a.type != ValueType::NUMBER || b.type != ValueType::NUMBER) {
                    runtimeError("Operands must be numbers for '*'");
                }
                push(Value::makeNumber(a.number * b.number));
                break;
            }
            case OpCode::DIV: {
                Value b = pop();
                Value a = pop();
                if (a.type != ValueType::NUMBER || b.type != ValueType::NUMBER) {
                    runtimeError("Operands must be numbers for '/'");
                }
                if (b.number == 0) {
                    runtimeError("Division by zero");
                }
                push(Value::makeNumber(a.number / b.number));
                break;
            }
            case OpCode::NEG: {
                Value val = pop();
                if (val.type != ValueType::NUMBER) {
                    runtimeError("Operand must be a number for unary '-'");
                }
                push(Value::makeNumber(-val.number));
                break;
            }

            case OpCode::EQ: {
                Value b = pop();
                Value a = pop();
                push(Value::makeBool(valuesEqual(a, b)));
                break;
            }
            case OpCode::NEQ: {
                Value b = pop();
                Value a = pop();
                push(Value::makeBool(!valuesEqual(a, b)));
                break;
            }
            case OpCode::LT: {
                Value b = pop();
                Value a = pop();
                if (a.type != ValueType::NUMBER || b.type != ValueType::NUMBER) {
                    runtimeError("Operands must be numbers for '<'");
                }
                push(Value::makeBool(a.number < b.number));
                break;
            }
            case OpCode::GT: {
                Value b = pop();
                Value a = pop();
                if (a.type != ValueType::NUMBER || b.type != ValueType::NUMBER) {
                    runtimeError("Operands must be numbers for '>'");
                }
                push(Value::makeBool(a.number > b.number));
                break;
            }
            case OpCode::LTE: {
                Value b = pop();
                Value a = pop();
                if (a.type != ValueType::NUMBER || b.type != ValueType::NUMBER) {
                    runtimeError("Operands must be numbers for '<='");
                }
                push(Value::makeBool(a.number <= b.number));
                break;
            }
            case OpCode::GTE: {
                Value b = pop();
                Value a = pop();
                if (a.type != ValueType::NUMBER || b.type != ValueType::NUMBER) {
                    runtimeError("Operands must be numbers for '>='");
                }
                push(Value::makeBool(a.number >= b.number));
                break;
            }
            case OpCode::NOT: {
                Value val = pop();
                push(Value::makeBool(!val.isTruthy()));
                break;
            }

            case OpCode::JMP: {
                int16_t offset = readI16();
                ip() += offset;
                break;
            }
            case OpCode::JMP_IF_FALSE: {
                int16_t offset = readI16();
                if (!peek().isTruthy()) {
                    ip() += offset;
                }
                break;
            }

            case OpCode::CALL: {
                uint8_t argCount = readByte();
                if (!callValue(peek(argCount), argCount)) {
                    return;
                }
                break;
            }
            case OpCode::CLOSURE: {
                uint16_t fnIdx = readU16();
                auto fn = std::static_pointer_cast<FunctionObj>(
                    currentChunk().objectConstants[fnIdx]
                );
                auto closure = std::make_shared<ClosureObj>(fn);
                push(Value::makeObj(closure));

                for (int i = 0; i < fn->upvalueCount; i++) {
                    uint8_t isLocal = readByte();
                    uint8_t index = readByte();
                    if (isLocal) {
                        closure->upvalues[i] = captureUpvalue(&frames_.back().slots[index]);
                    } else {
                        closure->upvalues[i] = currentClosure()->upvalues[index];
                    }
                }
                break;
            }
            case OpCode::RET: {
                Value result = pop();
                closeUpvalues(frames_.back().slots);
                frames_.pop_back();
                if (frames_.empty()) {
                    pop();
                    return;
                }
                stack_.resize(static_cast<size_t>(frames_.back().slots - stack_.data() - 1));
                push(result);
                break;
            }
            case OpCode::CLOSE_UPVALUE: {
                closeUpvalues(&stack_.back());
                pop();
                break;
            }

            case OpCode::PRINT: {
                Value val = pop();
                std::cout << val.toString() << std::endl;
                break;
            }
            case OpCode::POP: {
                pop();
                break;
            }

            case OpCode::HALT:
                return;

            default:
                runtimeError("Unknown opcode");
                break;
        }
    }
}

void VM::push(Value value) {
    stack_.push_back(std::move(value));
}

Value VM::pop() {
    if (stack_.empty()) {
        runtimeError("Stack underflow");
    }
    Value val = std::move(stack_.back());
    stack_.pop_back();
    return val;
}

Value& VM::peek(int distance) {
    if ((size_t)distance >= stack_.size()) {
        runtimeError("Stack underflow in peek");
    }
    return stack_[stack_.size() - 1 - distance];
}

void VM::resetStack() {
    stack_.clear();
    frames_.clear();
}

Value VM::readNumber() {
    uint64_t bits = 0;
    std::memcpy(&bits, ip(), 8);
    ip() += 8;
    double val;
    std::memcpy(&val, &bits, 8);
    return Value::makeNumber(val);
}

uint8_t VM::readByte() {
    return *ip()++;
}

uint16_t VM::readU16() {
    uint16_t val = static_cast<uint16_t>(ip()[0]) | (static_cast<uint16_t>(ip()[1]) << 8);
    ip() += 2;
    return val;
}

int16_t VM::readI16() {
    int16_t val;
    std::memcpy(&val, ip(), 2);
    ip() += 2;
    return val;
}

void VM::runtimeError(const std::string& message) {
    if (!frames_.empty()) {
        int line = currentChunk().lines[ip() - currentChunk().code.data() - 1];
        std::cerr << "[Line " << line << "] ";
    }
    throw RuntimeError(message);
}

void VM::debugPrint() {
    if (frames_.empty()) return;

    size_t offset = ip() - currentChunk().code.data();
    int line = (offset < currentChunk().lines.size()) ? currentChunk().lines[offset] : 0;
    OpCode op = static_cast<OpCode>(*ip());

    std::cerr << "0x" << std::setw(4) << std::setfill('0') << std::hex << offset
              << std::dec << "  L" << std::setw(3) << line << "  "
              << std::left << std::setw(16) << opcodeToString(op);

    const uint8_t* savedIp = ip();
    switch (op) {
        case OpCode::PUSH_NUM: {
            ip()++;
            Value v = readNumber();
            std::cerr << " " << v.toString();
            break;
        }
        case OpCode::PUSH_STR: {
            ip()++;
            uint16_t idx = readU16();
            if (idx < currentChunk().stringConstants.size()) {
                std::cerr << " \"" << currentChunk().stringConstants[idx] << "\"";
            }
            break;
        }
        case OpCode::LOAD:
        case OpCode::STORE: {
            ip()++;
            uint16_t slot = readU16();
            std::cerr << " " << slot;
            break;
        }
        case OpCode::GET_UPVALUE:
        case OpCode::SET_UPVALUE: {
            ip()++;
            uint16_t slot = readU16();
            std::cerr << " " << slot;
            break;
        }
        case OpCode::JMP:
        case OpCode::JMP_IF_FALSE: {
            ip()++;
            int16_t off = readI16();
            std::cerr << " -> " << (ip() + off - currentChunk().code.data());
            break;
        }
        case OpCode::CALL: {
            ip()++;
            uint8_t argc = readByte();
            std::cerr << " " << (int)argc;
            break;
        }
        case OpCode::CLOSURE: {
            ip()++;
            uint16_t idx = readU16();
            auto fn = std::static_pointer_cast<FunctionObj>(
                currentChunk().objectConstants[idx]
            );
            std::cerr << " " << (fn->name.empty() ? "<anon>" : fn->name)
                      << " upvalues=" << fn->upvalueCount;
            ip() += fn->upvalueCount * 2;
            break;
        }
        default:
            ip()++;
            break;
    }
    ip() = savedIp;

    std::cerr << std::right;
    std::cerr << "   | stack: [";
    for (size_t i = 0; i < stack_.size(); i++) {
        if (i > 0) std::cerr << ", ";
        std::cerr << stack_[i].toString();
    }
    std::cerr << "]" << std::endl;
}

bool VM::callValue(Value callee, int argCount) {
    if (!callee.isClosure()) {
        runtimeError("Can only call functions");
        return false;
    }
    return call(callee.asClosure(), argCount);
}

bool VM::call(std::shared_ptr<ClosureObj> closure, int argCount) {
    if (argCount != closure->function->arity) {
        runtimeError("Expected " + std::to_string(closure->function->arity) +
                      " arguments but got " + std::to_string(argCount));
        return false;
    }
    if (frames_.size() >= 255) {
        runtimeError("Stack overflow: too many nested function calls");
        return false;
    }
    Value* closureSlot = &stack_[stack_.size() - argCount - 1];
    Value* slots = closureSlot + 1;
    frames_.emplace_back(std::move(closure), closureSlot->asClosure()->function->chunk.code.data(), slots);
    return true;
}

std::shared_ptr<UpvalueObj> VM::captureUpvalue(Value* local) {
    std::shared_ptr<UpvalueObj> prevUpvalue = nullptr;
    std::shared_ptr<UpvalueObj> upvalue = openUpvalues_;

    while (upvalue && upvalue->location > local) {
        prevUpvalue = upvalue;
        upvalue = upvalue->next;
    }

    if (upvalue && upvalue->location == local) {
        return upvalue;
    }

    auto createdUpvalue = std::make_shared<UpvalueObj>(local);
    createdUpvalue->next = upvalue;

    if (!prevUpvalue) {
        openUpvalues_ = createdUpvalue;
    } else {
        prevUpvalue->next = createdUpvalue;
    }

    return createdUpvalue;
}

void VM::closeUpvalues(Value* last) {
    while (openUpvalues_ && openUpvalues_->location >= last) {
        openUpvalues_->close();
        openUpvalues_ = openUpvalues_->next;
    }
}

bool VM::valuesEqual(const Value& a, const Value& b) {
    if (a.type != b.type) return false;
    switch (a.type) {
        case ValueType::NUMBER: return a.number == b.number;
        case ValueType::STRING: return a.str == b.str;
        case ValueType::BOOL: return a.boolean == b.boolean;
        case ValueType::NULL_: return true;
        case ValueType::OBJ: return a.obj.get() == b.obj.get();
    }
    return false;
}

}
