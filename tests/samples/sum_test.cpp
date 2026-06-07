#include <iostream>
#include <conio.h>

int main() {
    // Declare variables to store integers
    int firstNumber = 0;
    int secondNumber = 0;
    int sum = 0;

    // Prompt user and take the first input
    std::cout << "Enter first number: ";
    std::cin >> firstNumber;

    // Prompt user and take the second input
    std::cout << "Enter second number: ";
    std::cin >> secondNumber;

    // Calculate the total
    sum = firstNumber + secondNumber;

    // Display the final output
    std::cout << "The sum of " << firstNumber << " and " << secondNumber << " is: " << sum << std::endl;

    getch();
    return 0;
}
