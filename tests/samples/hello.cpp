// hello.cpp
// Simple Hello World test using extern printf linkage

extern "C" int printf(const char* format, ...);

int main() {
    printf("Hello, World from C++ Compiler!\n");
    return 0;
}
