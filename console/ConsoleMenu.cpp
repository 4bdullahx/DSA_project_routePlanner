// ConsoleMenu.cpp - the console menu. Every algorithm lives in core/; this file only asks and prints.
#include "ConsoleMenu.h"
#include <iostream>
#include "../core/Dijkstra.h"
#include "../core/Report.h"
#include "../core/Benchmark.h"
#include "../core/StopSelection.h"
#include "../core/TextUtils.h"

// Fill the AVL tree with every name and build the nearby graph at the default radius.
ConsoleMenu::ConsoleMenu(const CityMap& cityMap) : map(cityMap) {
    for (int i = 0; i < map.placeCount(); i++) {
        names.insert(map.nameOf(i), i);
    }
    radiusKm = DEFAULT_RADIUS_KM;
    zones.build(map, radiusKm);
    inputClosed = false;
}

// Print the prompt and read one line (empty string at end of input).
std::string ConsoleMenu::readLine(const char* prompt) {
    std::cout << prompt;
    std::string line;
    if (!std::getline(std::cin, line)) {
        inputClosed = true;
        return "";
    }
    return line;
}

// Accept a place number (0-19) or a name (looked up in the AVL tree). Re-asks until valid.
int ConsoleMenu::readPlace(const char* prompt, bool allowBlank) {
    while (!inputClosed) {
        std::string text = readLine(prompt);
        if (makeKey(text).empty()) {
            if (allowBlank || inputClosed) return -1;
            continue;
        }
        double number = 0.0;
        if (parseNumber(makeKey(text).c_str(), number)) {
            int id = (int)number;
            if (id >= 0 && id < map.placeCount() && id == number) return id;
        } else {
            int id = names.find(text);
            if (id == -1) id = map.findPartial(text);
            if (id != -1) return id;
        }
        std::cout << "  Unknown or ambiguous place '" << text << "'. Type a number 0-" << (map.placeCount() - 1)
                  << " or a name (option 1 lists them).\n";
    }
    return -1;
}

// Read a positive number; blank keeps the default.
double ConsoleMenu::readNumber(const char* prompt, double defaultValue) {
    while (!inputClosed) {
        std::string text = readLine(prompt);
        if (makeKey(text).empty()) return defaultValue;
        double value = 0.0;
        if (parseNumber(makeKey(text).c_str(), value) && value > 0.0) return value;
        std::cout << "  Please type a number greater than 0.\n";
    }
    return defaultValue;
}

// y/n question; blank keeps the default.
bool ConsoleMenu::readYesNo(const char* prompt, bool defaultValue) {
    std::string key = makeKey(readLine(prompt));
    if (key.empty()) return defaultValue;
    return key[0] == 'y';
}

// Show the main menu.
void ConsoleMenu::showMenu() {
    std::cout << "\n=== Lahore City Route Planner ===\n"
              << "  1. List places (by number and alphabetical - AVL tree)\n"
              << "  2. Look up a place by name (AVL tree)\n"
              << "  3. Show the graph (matrix, adjacency list, memory comparison)\n"
              << "  4. Plan a trip (best order, comparison, zone day plan)\n"
              << "  5. Shortest drive between two places (both directions)\n"
              << "  6. Places within X km (sort + binary search) and k nearest (heap)\n"
              << "  7. Zones (nearby graph: DFS, BFS hops, Prim)\n"
              << "  8. Sorting benchmark\n"
              << "  9. Trace mode: Dijkstra step by step\n"
              << " 10. Trace mode: backtracking recursion tree (up to 4 stops)\n"
              << "  0. Exit\n";
}

// Main loop: read a choice, run it, repeat.
void ConsoleMenu::run() {
    while (!inputClosed) {
        showMenu();
        std::string choice = makeKey(readLine("Choice: "));
        if (choice == "0" || inputClosed) break;
        else if (choice.empty()) continue;
        else if (choice == "1") listPlaces();
        else if (choice == "2") lookUpPlace();
        else if (choice == "3") showGraph();
        else if (choice == "4") planTrip();
        else if (choice == "5") shortestBothWays();
        else if (choice == "6") placesWithin();
        else if (choice == "7") showZones();
        else if (choice == "8") sortingBenchmark();
        else if (choice == "9") traceDijkstra();
        else if (choice == "10") traceBacktracking();
        else std::cout << "  Please choose 0-10.\n";
    }
    std::cout << "Goodbye.\n";
}

// Option 1.
void ConsoleMenu::listPlaces() {
    printPlaceList(std::cout, map);
    std::cout << "\n";
    printAlphabetical(std::cout, map, names);
}

// Option 2.
void ConsoleMenu::lookUpPlace() {
    std::string text = readLine("Place name: ");
    int id = names.find(text);
    if (id == -1) {
        std::cout << "  Not found.\n";
        return;
    }
    const Place& p = map.place(id);
    std::cout << "  #" << id << " " << p.name << " (" << categoryName(p.category) << "), lat "
              << p.lat << ", lon " << p.lon << "\n";
}

// Option 3.
void ConsoleMenu::showGraph() {
    printMapSummary(std::cout, map);
    std::cout << "\n";
    map.printMatrix(std::cout);
    std::cout << "\n";
    map.printAdjacencyList(std::cout);
    std::cout << "\n";
    map.printMemoryComparison(std::cout);
}

// Add stops one at a time; 'u' undoes the last one (StopSelection uses a stack).
void ConsoleMenu::readStops(TripRequest& trip, int maxStops) {
    StopSelection selection;
    std::cout << "Add places to visit (name or number). 'u' = undo last, blank = done. Max " << maxStops << ".\n";
    while (!inputClosed) {
        std::string text = readLine("  Add stop: ");
        std::string key = makeKey(text);
        if (key.empty()) break;
        if (key == "u") {
            int undone = selection.undoLast();
            std::cout << (undone == -1 ? "  Nothing to undo.\n" : "  Removed " + map.nameOf(undone) + "\n");
            continue;
        }
        double number = 0.0;
        int id = parseNumber(key.c_str(), number) ? (int)number : names.find(text);
        if (id == -1) id = map.findPartial(text);
        if (id < 0 || id >= map.placeCount()) { std::cout << "  Unknown or ambiguous place.\n"; continue; }
        if (!selection.add(id)) { std::cout << "  Already chosen.\n"; continue; }
        std::cout << "  Stops so far: " << selection.size() << "\n";
    }
    trip.stops = selection.stops();
}

// Ask start, trip type, end, stops and fuel numbers.
bool ConsoleMenu::readTrip(TripRequest& trip, int maxStops) {
    trip.start = readPlace("Start place: ", false);
    trip.roundTrip = readYesNo("Round trip back to the start? (y/n) [y]: ", true);
    if (!trip.roundTrip) {
        trip.end = readPlace("End place: ", false);
    }
    readStops(trip, maxStops);
    if (inputClosed) return false;
    fuel.kmPerLitre = readNumber("Fuel economy km/litre [10]: ", fuel.kmPerLitre);
    fuel.pricePerLitre = readNumber("Petrol price Rs/litre [270, use today's price]: ", fuel.pricePerLitre);
    fuel.averageSpeedKmh = readNumber("Average city speed km/h [25]: ", fuel.averageSpeedKmh);
    trip.fuel = fuel;
    return true;
}

// Option 4.
void ConsoleMenu::planTrip() {
    TripRequest trip;
    if (!readTrip(trip, MAX_EXACT_STOPS)) return;
    RoutePlanner planner(map);
    if (!planner.prepare(trip, std::cout)) {
        std::cout << "Please fix the problems above and try again.\n";
        return;
    }
    std::cout << "\n";
    planner.printStopTable(std::cout);
    std::cout << "\n";
    printFullPlan(std::cout, map, planner, zones);
}

// Option 5.
void ConsoleMenu::shortestBothWays() {
    int a = readPlace("First place: ", false);
    int b = readPlace("Second place: ", false);
    if (a < 0 || b < 0) return;
    printBothDirections(std::cout, map, a, b);
}

// Option 6.
void ConsoleMenu::placesWithin() {
    int start = readPlace("From place: ", false);
    if (start < 0) return;
    double km = readNumber("Within how many km? [5]: ", 5.0);
    printPlacesWithin(std::cout, map, start, km);
    int k = (int)readNumber("How many nearest places (k)? [3]: ", 3.0);
    printKNearest(std::cout, map, start, k);
}

// Option 7: rebuild the nearby graph for a new radius, show zones, BFS, DFS order and Prim.
void ConsoleMenu::showZones() {
    radiusKm = readNumber("Zone radius R in km (1-5) [current]: ", radiusKm);
    zones.build(map, radiusKm);
    printZones(std::cout, map, zones);
    int from = readPlace("BFS hops - from place (blank to skip): ", true);
    if (from >= 0) {
        int to = readPlace("BFS hops - to place: ", false);
        DynArray<int> path;
        int hops = zones.bfsHops(from, to, path, &std::cout);
        if (hops == -1) std::cout << "  Not connected: the two places are in different zones.\n";
        else {
            std::cout << "  " << hops << " nearby hops:";
            for (int i = 0; i < path.size(); i++) std::cout << (i ? " -> " : " ") << map.nameOf(path.get(i));
            std::cout << "\n";
        }
    }
    int start = readPlace("DFS order (iterative, with stack trace) - from place (blank to skip): ", true);
    if (start >= 0) {
        DynArray<int> order;
        zones.dfsOrderIterative(start, order, &std::cout);
    }
    DynArray<MstEdge> tree;
    double total = zones.primMST(tree);
    std::cout << "Prim minimum spanning forest (symmetrised weights, extra analysis only): "
              << tree.size() << " links, " << total << " km\n";
    for (int i = 0; i < tree.size(); i++) {
        std::cout << "  " << map.nameOf(tree.get(i).from) << " - " << map.nameOf(tree.get(i).to)
                  << "  " << tree.get(i).km << " km\n";
    }
}

// Option 8.
void ConsoleMenu::sortingBenchmark() {
    int sizes[] = {100, 1000, 5000};
    DynArray<BenchmarkRow> rows;
    std::cout << "Sorting random arrays of 100, 1,000 and 5,000 values...\n";
    runBenchmark(sizes, 3, rows);
    printBenchmark(std::cout, rows);
}

// Option 9.
void ConsoleMenu::traceDijkstra() {
    int source = readPlace("Dijkstra from place: ", false);
    if (source < 0) return;
    std::cout << "Place numbers:\n";
    printPlaceList(std::cout, map);
    std::cout.setf(std::ios::fixed);
    std::cout.precision(1);
    ShortestPaths sp(map);
    sp.run(source, &std::cout);
    int target = readPlace("Show the path to place (blank to skip): ", true);
    if (target >= 0) {
        DynArray<int> path;
        sp.pathTo(target, path);
        std::cout << "Path rebuilt from prev[] with a stack:";
        for (int i = 0; i < path.size(); i++) std::cout << (i ? " -> " : " ") << map.nameOf(path.get(i));
        std::cout << "  (" << sp.distanceTo(target) << " km)\n";
    }
}

// Option 10.
void ConsoleMenu::traceBacktracking() {
    TripRequest trip;
    if (!readTrip(trip, MAX_TRACE_STOPS)) return;
    if (trip.stops.size() > MAX_TRACE_STOPS) {
        std::cout << "Trace mode allows at most " << MAX_TRACE_STOPS << " stops.\n";
        return;
    }
    RoutePlanner planner(map);
    if (!planner.prepare(trip, std::cout)) return;
    planner.printStopTable(std::cout);
    std::cout << "\nRecursion tree (each line = one choice; PRUNED = already longer than the best):\n";
    RouteResult exact = planner.solveExact(&std::cout);
    std::cout << "\n";
    printRoute(std::cout, map, exact);
}
