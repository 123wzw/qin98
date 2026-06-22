// 基本函数定义和调用
fun add(a, b) {
    return a + b;
}

fun greet(name) {
    print("Hello, " + name + "!");
}

let result = add(3, 5);
print("3 + 5 = " + result);
greet("MiniScript");

// 递归函数
fun factorial(n) {
    if (n <= 1) {
        return 1;
    }
    return n * factorial(n - 1);
}

print("Factorial of 5 = " + factorial(5));
