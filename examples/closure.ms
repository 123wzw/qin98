// 闭包示例 - 捕获外部变量
fun makeCounter() {
    let count = 0;
    return fun() {
        count = count + 1;
        return count;
    };
}

let counter1 = makeCounter();
let counter2 = makeCounter();

print("Counter 1:");
print(counter1());
print(counter1());
print(counter1());

print("");
print("Counter 2 (independent):");
print(counter2());
print(counter2());

print("");
print("Counter 1 again:");
print(counter1());
