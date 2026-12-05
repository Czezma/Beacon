#include "utilities.h"
#include <iostream>
#include <string>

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