// 斐波那契数列 - 综合示例
print("Fibonacci sequence:");

let n = 10;
let a = 0;
let b = 1;
let i = 0;

while (i < n) {
    print(a);
    let next = a + b;
    a = b;
    b = next;
    i = i + 1;
}

print("");
print("Factorial of 10:");

let fact = 1;
let j = 1;
while (j <= 10) {
    fact = fact * j;
    j = j + 1;
}
print(fact);
