#ifndef MINISCRIPT_BYTECODE_H
#define MINISCRIPT_BYTECODE_H

#include <cstdint>
#include <string>
#include <vector>
#include <memory>

namespace miniscript {

enum class OpCode : uint8_t {
    PUSH_NUM    = 0x01,
    PUSH_STR    = 0x02,
    PUSH_TRUE   = 0x03,
    PUSH_FALSE  = 0x04,
    PUSH_NULL   = 0x05,

    LOAD        = 0x10,
    STORE       = 0x11,
    GET_UPVALUE = 0x12,
    SET_UPVALUE = 0x13,

    ADD         = 0x20,
    SUB         = 0x21,
    MUL         = 0x22,
    DIV         = 0x23,
    NEG         = 0x24,

    EQ          = 0x30,
    NEQ         = 0x31,
    LT          = 0x32,
    GT          = 0x33,
    LTE         = 0x34,
    GTE         = 0x35,
    NOT         = 0x36,

    JMP         = 0x40,
    JMP_IF_FALSE= 0x41,

    CALL        = 0x48,
    CLOSURE     = 0x49,
    RET         = 0x4A,
    CLOSE_UPVALUE = 0x4B,

    PRINT       = 0x50,
    POP         = 0x51,

    HALT        = 0xFF
};

enum class ValueType {
    NUMBER,
    STRING,
    BOOL,
    NULL_,
    OBJ
};

enum class ObjType {
    FUNCTION,
    CLOSURE,
    UPVALUE
};

struct Obj {
    ObjType type;
    explicit Obj(ObjType t) : type(t) {}
    virtual ~Obj() = default;
};

struct Chunk {
    std::vector<uint8_t> code;
    std::vector<std::string> stringConstants;
    std::vector<std::shared_ptr<Obj>> objectConstants;
    std::vector<int> lines;

    void write(uint8_t byte, int line);
    void writeOp(OpCode op, int line);
    uint16_t addStringConstant(const std::string& s);
    uint16_t addObjectConstant(std::shared_ptr<Obj> obj);

    size_t size() const { return code.size(); }
};

struct FunctionObj : Obj {
    std::string name;
    int arity;
    int upvalueCount;
    Chunk chunk;

    FunctionObj() : Obj(ObjType::FUNCTION), arity(0), upvalueCount(0) {}
    FunctionObj(std::string n) : Obj(ObjType::FUNCTION), name(std::move(n)), arity(0), upvalueCount(0) {}
};

struct UpvalueObj;

struct ClosureObj : Obj {
    std::shared_ptr<FunctionObj> function;
    std::vector<std::shared_ptr<UpvalueObj>> upvalues;

    explicit ClosureObj(std::shared_ptr<FunctionObj> fn)
        : Obj(ObjType::CLOSURE), function(std::move(fn)) {
        upvalues.resize(function->upvalueCount);
    }
};

struct UpvalueObj : Obj {
    Value* location;
    Value closed;
    std::shared_ptr<UpvalueObj> next;

    explicit UpvalueObj(Value* slot)
        : Obj(ObjType::UPVALUE), location(slot), next(nullptr) {}

    void close() {
        closed = *location;
        location = &closed;
    }
};

struct Value {
    ValueType type;
    double number;
    std::string str;
    bool boolean;
    std::shared_ptr<Obj> obj;

    Value() : type(ValueType::NULL_), number(0), boolean(false) {}
    Value(double n) : type(ValueType::NUMBER), number(n), boolean(false) {}
    Value(std::string s) : type(ValueType::STRING), number(0), str(std::move(s)), boolean(false) {}
    Value(bool b) : type(ValueType::BOOL), number(0), boolean(b) {}
    Value(std::shared_ptr<Obj> o) : type(ValueType::OBJ), number(0), boolean(false), obj(std::move(o)) {}

    static Value makeNull() { return Value(); }
    static Value makeNumber(double n) { return Value(n); }
    static Value makeString(std::string s) { return Value(std::move(s)); }
    static Value makeBool(bool b) { return Value(b); }
    static Value makeObj(std::shared_ptr<Obj> o) { return Value(std::move(o)); }

    bool isFunction() const { return type == ValueType::OBJ && obj && obj->type == ObjType::FUNCTION; }
    bool isClosure() const { return type == ValueType::OBJ && obj && obj->type == ObjType::CLOSURE; }
    bool isUpvalue() const { return type == ValueType::OBJ && obj && obj->type == ObjType::UPVALUE; }

    std::shared_ptr<FunctionObj> asFunction() const { return std::static_pointer_cast<FunctionObj>(obj); }
    std::shared_ptr<ClosureObj> asClosure() const { return std::static_pointer_cast<ClosureObj>(obj); }
    std::shared_ptr<UpvalueObj> asUpvalue() const { return std::static_pointer_cast<UpvalueObj>(obj); }

    bool isTruthy() const;
    std::string toString() const;
};

const char* opcodeToString(OpCode op);

}

#endif
