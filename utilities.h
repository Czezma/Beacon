#ifndef UTILITIES_H
#define UTILITIES_H
#include <string>
#include <iostream>

/* Function prototypes. */

int getIntegerInput(std::string prompt);

// Duration (minutes) and interval (seconds) input validation.
int getPositiveIntegerInput(std::string prompt);

// Input validation for string input.
std::string getStringInput(std::string prompt);

// Prints a bar of equal signs
// for formatting purposes.
void printBar(int width, std::ostream& out = std::cout);

// Centers text within width characters.
void centerText(std::string text, int width, std::ostream& out = std::cout);

#endif