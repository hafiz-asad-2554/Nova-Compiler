// control_flow.cpp
// Test if-else statements, while loops, and for loops

extern "C" int printf(const char* format, ...);

int main() {
    int value = 42;

    if (value > 50) {
        printf("Greater than 50\n");
    } else {
        printf("Less than or equal to 50\n");
    }

    // While loop test
    int count = 0;
    while (count < 5) {
        printf("Count: %d\n", count);
        count = count + 1;
    }

    // For loop test with break/continue
    int i = 0;
    for (i = 0; i < 10; i = i + 1) {
        if (i == 3) {
            continue; // Skip 3
        }
        if (i == 7) {
            break; // Stop at 7
        }
        printf("i = %d\n", i);
    }

    return 0;
}
