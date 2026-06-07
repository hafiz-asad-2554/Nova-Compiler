// fibonacci.cpp
// Test recursive functions

extern "C" int printf(const char* format, ...);

int fib(int n) {
    if (n <= 1) {
        return n;
    }
    return fib(n - 1) + fib(n - 2);
}

int main() {
    int val = 10;
    int result = fib(val);
    printf("Fibonacci of %d is %d\n", val, result);
    return 0;
}
