// arithmetic.cpp
// Test simple variable declarations and arithmetic expressions

extern "C" int printf(const char* format, ...);

int main() {
    int a = 10;
    int b = 20;
    int c = a + b * 2; // Operator precedence test: c = 10 + 40 = 50
    double x = 5.5;
    double y = 1.1;
    double z = x / y; // Floating point division test: z = 5.0
    
    printf("a = %d, b = %d, c = %d\n", a, b, c);
    printf("x = %f, y = %f, z = %f\n", x, y, z);
    
    return 0;
}
