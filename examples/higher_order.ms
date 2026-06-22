// 高阶函数示例 - 函数作为参数和返回值
fun applyTwice(fn, x) {
    return fn(fn(x));
}

fun addOne(x) {
    return x + 1;
}

fun multiplyByTwo(x) {
    return x * 2;
}

print("Apply addOne twice to 5:");
print(applyTwice(addOne, 5));

print("");
print("Apply multiplyByTwo twice to 3:");
print(applyTwice(multiplyByTwo, 3));

// 带参数的闭包
fun makeAdder(x) {
    return fun(y) {
        return x + y;
    };
}

let add5 = makeAdder(5);
let add10 = makeAdder(10);

print("");
print("add5(3) = " + add5(3));
print("add10(3) = " + add10(3));
print("add5(10) = " + add5(10));

// 匿名函数直接调用
print("");
print("Anonymous function call:");
print((fun(x) { return x * x; })(7));
