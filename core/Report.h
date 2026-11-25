// Report.h - turns results into readable text. Shared by the console and the GUI
// (the GUI passes a string stream and shows the text), so both print the same thing.
#ifndef REPORT_H
#define REPORT_H

#include <iostream>
#include "CityMap.h"
#include "RoutePlanner.h"
#include "NearbyGraph.h"
#include "AVLTree.h"

void printTime(std::ostream& out, double minutes);                        // "1 h 41 min"
void printRoute(std::ostream& out, const CityMap& map, const RouteResult& route);
void printComparison(std::ostream& out, const DynArray<ComparisonRow>& rows);
void printZonePlan(std::ostream& out, const CityMap& map, const RouteResult& route,
                   const DynArray<int>& zoneOfStop);
void printZones(std::ostream& out, const CityMap& map, const NearbyGraph& graph);
void printBothDirections(std::ostream& out, const CityMap& map, int a, int b);
void printPlacesWithin(std::ostream& out, const CityMap& map, int start, double maxKm);
void printKNearest(std::ostream& out, const CityMap& map, int start, int k);
void printPlaceList(std::ostream& out, const CityMap& map);               // by id, with category
void printAlphabetical(std::ostream& out, const CityMap& map, const AVLTree& tree);
void printMapSummary(std::ostream& out, const CityMap& map);               // asymmetry + shortcut facts
void printFullPlan(std::ostream& out, const CityMap& map, RoutePlanner& planner, const NearbyGraph& zones);

#endif
