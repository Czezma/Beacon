#include "utilities.h"
#include <iostream>
#include <string>
#include <limits>


/* Provides input validation for 
   the menu choice in main. */
int getIntegerInput(std::string prompt) {

    // Holds user input.
    int input;

    while (true) {

        std::cout << prompt;

        // If the input is successful,
        if (std::cin >> input) {

            // Send the input back out.
            std::cin.ignore(std::numeric_limits<std::streamsize>::max(), '\n');
            return input;
        }

        // Display err.
        std::cerr << "Invalid input. Please enter a number.\n";

        // Clear the input buffer.
        std::cin.clear();
        std::cin.ignore(std::numeric_limits<std::streamsize>::max(), '\n');
    }
}

/* Input validation specifically for positive ints. */
int getPositiveIntegerInput(std::string prompt) {

    // Keep asking until int is positive.
    while (true) {
       int value = getIntegerInput(prompt);

       if (value > 0)
        return value;
       else 
        std::cout << "Please enter a number greater than 0.\n";
    }
}

std::string getStringInput(std::string prompt) {

    // Holds user input.
    std::string input;

    while (true) {

        std::cout << prompt;

        // If the input is successful,
        if (std::getline(std::cin, input) && !input.empty()) { return input; }

        // Otherwise, display err.
        std::cout << "Input cannot be empty.\n";
    }
}

/* Prints a bar of equal signs
   for formatting purposes. */
void printBar(int width, std::ostream& out) {

    out << std::string(width, '=') << std::endl;
}

// Centers text within width characters.
void centerText(std::string text, int width, std::ostream& out) {

    // Width cannot be less than zero.
    if (width < 0) {
        out << "Width cannot be less than 0. Please try again.\n";

        return;
    }

    // Calculate the padding. 
    int padding = (width - static_cast<int>(text.length())) / 2;

    // If the padding goes negative,
    if (padding < 0) {

        padding = 0;
    }

    // Print out the result: print the whitespace "padding" amount of times.
    out << std::string(padding, ' ') << text << std::endl;
}