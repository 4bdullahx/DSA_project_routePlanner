// Place.h - one place on the map and the list of categories.
#ifndef PLACE_H
#define PLACE_H

#include <string>

// Categories used for filtering. To add a category: add a name here (before
// CATEGORY_COUNT) and its text in CATEGORY_NAMES in Place.cpp.
enum Category {
    CAT_HERITAGE = 0,
    CAT_FOOD,
    CAT_SHOPPING,
    CAT_MALL,
    CAT_LANDMARK,
    CAT_TRANSPORT,
    CATEGORY_COUNT
};

struct Place {
    std::string name;   // display name with spaces, e.g. "Lahore Fort"
    int category;       // one of the Category values
    double lat;         // latitude  - used ONLY to draw the GUI map
    double lon;         // longitude - used ONLY to draw the GUI map
};

// Text for a category number, e.g. CAT_FOOD -> "food".
const char* categoryName(int category);

// Category number for a word such as "heritage", or -1 if unknown.
int categoryFromText(const char* text);

#endif
