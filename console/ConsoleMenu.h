// ConsoleMenu.h - text menu that drives core/. Works without Qt; used for the viva.
#ifndef CONSOLEMENU_H
#define CONSOLEMENU_H

#include <string>
#include "../core/CityMap.h"
#include "../core/AVLTree.h"
#include "../core/NearbyGraph.h"
#include "../core/FuelModel.h"
#include "../core/RoutePlanner.h"

class ConsoleMenu {
public:
    explicit ConsoleMenu(const CityMap& map);
    void run();                                   // show the menu until the user exits

private:
    const CityMap& map;
    AVLTree names;            // place names for typed lookup
    NearbyGraph zones;        // nearby graph for the current radius
    double radiusKm;
    FuelSettings fuel;
    bool inputClosed;         // true once std::cin reaches end of file

    void showMenu();
    std::string readLine(const char* prompt);
    int readPlace(const char* prompt, bool allowBlank);
    double readNumber(const char* prompt, double defaultValue);
    bool readYesNo(const char* prompt, bool defaultValue);
    bool readTrip(TripRequest& trip, int maxStops);
    void readStops(TripRequest& trip, int maxStops);

    void listPlaces();
    void lookUpPlace();
    void showGraph();
    void planTrip();
    void shortestBothWays();
    void placesWithin();
    void showZones();
    void sortingBenchmark();
    void traceDijkstra();
    void traceBacktracking();
};

#endif
