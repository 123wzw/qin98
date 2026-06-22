#ifndef MINISCRIPT_VM_H
#define MINISCRIPT_VM_H

#include <vector>
#include <string>
#include <stdexcept>
#include <memory>
#include <iostream>
#include "../compiler/bytecode.h"

namespace miniscript {

class RuntimeError : public std::runtime_error {
public:
    RuntimeError(const std::string& msg) : std::runtime_error(msg) {}
};

struct CallFrame {
    std::shared_ptr<ClosureObj> closure;
    const uint8_t* ip;
    Value* slots;

    CallFrame(std::shared_ptr<ClosureObj> c, const uint8_t* codeStart, Value* s)
        : closure(std::move(c)), ip(codeStart), slots(s) {}
};

class VM {
public:
    VM();
    void interpret(std::shared_ptr<FunctionObj> mainFn, bool debug = false);

private:
    std::vector<CallFrame> frames_;
    std::vector<Value> stack_;
    std::shared_ptr<UpvalueObj> openUpvalues_;
    bool debug_;

    const uint8_t*& ip();
    std::shared_ptr<ClosureObj> currentClosure();
    Chunk& currentChunk();

    void push(Value value);
    Value pop();
    Value& peek(int distance = 0);
    void resetStack();

    Value readNumber();
    uint8_t readByte();
    uint16_t readU16();
    int16_t readI16();

    void runtimeError(const std::string& message);
    void debugPrint();
    void printStack();

    bool callValue(Value callee, int argCount);
    bool call(std::shared_ptr<ClosureObj> closure, int argCount);
    std::shared_ptr<UpvalueObj> captureUpvalue(Value* local);
    void closeUpvalues(Value* last);

    bool valuesEqual(const Value& a, const Value& b);
};

}

#endif
