#include <iostream>

int main() {
    int number = 0;
    unsigned long long factorial = 1; // Used to prevent overflow with larger numbers

    std::cout << "Enter a positive integer: ";
    std::cin >> number;

    // Error handling for negative inputs
    if (number < 0) {
        std::cout << "Error: Factorial of a negative number does not exist." << std::endl;
    } else {
        // Calculate factorial using a loop
        for (int i = 1; i <= number; ++i) {
            factorial *= i;
        }
        std::cout << "Factorial of " << number << " = " << factorial << std::endl;
    }
    return 0;
}
