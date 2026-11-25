// main.cpp (console) - load the map, then run the text menu.
// Usage: lahoreplanner_console [path/to/lahore_map.txt]
#include <iostream>
#include "../core/CityMap.h"
#include "ConsoleMenu.h"

int main(int argc, char* argv[]) {
    std::string path = findMapFile(argc > 1 ? argv[1] : 0);
    if (path.empty()) {
        std::cout << "Cannot find data/lahore_map.txt. Pass its path as the first argument.\n";
        return 1;
    }
    CityMap map;
    if (!map.loadFromFile(path.c_str(), std::cout)) {
        return 1;
    }
    ConsoleMenu menu(map);
    menu.run();
    return 0;
}
