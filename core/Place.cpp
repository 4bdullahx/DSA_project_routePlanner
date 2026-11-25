// Place.cpp - category names.
#include "Place.h"
#include <cstring>

// Same order as the Category enum.
static const char* CATEGORY_NAMES[CATEGORY_COUNT] = {
    "heritage", "food", "shopping", "mall", "landmark", "transport"
};

// Look up the text for a category number.
const char* categoryName(int category) {
    if (category < 0 || category >= CATEGORY_COUNT) {
        return "unknown";
    }
    return CATEGORY_NAMES[category];
}

// Linear search through CATEGORY_NAMES.
int categoryFromText(const char* text) {
    for (int i = 0; i < CATEGORY_COUNT; i++) {
        if (strcmp(text, CATEGORY_NAMES[i]) == 0) {
            return i;
        }
    }
    return -1;
}
