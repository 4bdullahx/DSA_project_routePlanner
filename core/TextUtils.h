// TextUtils.h - small hand-written text helpers used by the map loader and name lookup.
// (We write these ourselves so core/ needs only iostream, fstream, cmath, cstring.)
#ifndef TEXTUTILS_H
#define TEXTUTILS_H

#include <string>

// Split line into words separated by spaces/tabs. Writes '\0' into line and
// stores a pointer to each word in words[]. Returns the number of words (at most maxWords).
int splitWords(char* line, char* words[], int maxWords);

// Read a decimal number such as "12.5" or "-3". Returns false if text is not a number.
bool parseNumber(const char* text, double& value);

// Change underscores to spaces: "Lahore_Fort" -> "Lahore Fort".
std::string underscoresToSpaces(const char* text);

// Make a lookup key: lower case, underscores/dashes become spaces, extra spaces removed.
// "  minar_E-pakistan " -> "minar e pakistan"
std::string makeKey(const std::string& text);

// True if a and b are the same place name, ignoring case, underscores and dashes.
bool sameName(const std::string& a, const std::string& b);

#endif
