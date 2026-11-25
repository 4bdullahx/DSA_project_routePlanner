// TextUtils.cpp - hand-written text helpers.
#include "TextUtils.h"

// True for the characters that separate words on a line.
static bool isSpaceChar(char c) {
    return c == ' ' || c == '\t' || c == '\r' || c == '\n';
}

// Walk the line; at the start of each word save a pointer, at its end write '\0'.
int splitWords(char* line, char* words[], int maxWords) {
    int count = 0;
    int i = 0;
    while (line[i] != '\0') {
        while (isSpaceChar(line[i])) {
            line[i] = '\0';
            i++;
        }
        if (line[i] == '\0') {
            break;
        }
        if (count < maxWords) {
            words[count] = &line[i];
        }
        count++;
        while (line[i] != '\0' && !isSpaceChar(line[i])) {
            i++;
        }
    }
    return count;
}

// Parse [-]digits[.digits]. value = whole part + fraction part.
bool parseNumber(const char* text, double& value) {
    int i = 0;
    bool negative = false;
    if (text[i] == '-') {
        negative = true;
        i++;
    }
    double result = 0.0;
    int digits = 0;
    while (text[i] >= '0' && text[i] <= '9') {
        result = result * 10.0 + (text[i] - '0');
        digits++;
        i++;
    }
    if (text[i] == '.') {
        i++;
        double place = 0.1;
        while (text[i] >= '0' && text[i] <= '9') {
            result = result + (text[i] - '0') * place;
            place = place / 10.0;
            digits++;
            i++;
        }
    }
    if (digits == 0 || text[i] != '\0') {
        return false;   // empty, or a bad character such as "12x"
    }
    value = negative ? -result : result;
    return true;
}

// Copy text, replacing every '_' with ' '.
std::string underscoresToSpaces(const char* text) {
    std::string result = text;
    for (int i = 0; i < (int)result.size(); i++) {
        if (result[i] == '_') {
            result[i] = ' ';
        }
    }
    return result;
}

// Lower-case letter for c (only A-Z change).
static char lowerChar(char c) {
    if (c >= 'A' && c <= 'Z') {
        return (char)(c - 'A' + 'a');
    }
    return c;
}

// Build a normalised key: lower case, single spaces, no spaces at the ends.
std::string makeKey(const std::string& text) {
    std::string key;
    bool pendingSpace = false;
    for (int i = 0; i < (int)text.size(); i++) {
        char c = text[i];
        if (c == '_' || c == '-' || isSpaceChar(c)) {
            pendingSpace = true;
            continue;
        }
        if (pendingSpace && !key.empty()) {
            key += ' ';
        }
        pendingSpace = false;
        key += lowerChar(c);
    }
    return key;
}

// Two names match if their keys are equal.
bool sameName(const std::string& a, const std::string& b) {
    return makeKey(a) == makeKey(b);
}
