// RoutePlanner.h - finds the order of stops that uses the least petrol.
// Step 1 (prepare): validate the trip and build the "stop-to-stop table" by running
//         Dijkstra from the start and from every stop (shortest km between any two points).
// Step 2: choose an order of the stops:
//   - solveExact:            recursion/backtracking tries every order, prunes long partial routes
//   - solveNearestNeighbour: greedy, always drive to the closest unvisited stop
//   - typedOrder:            the order the user entered
//   - zonePlan:              visit all stops of one zone before moving to the next zone
// Step 3 (evaluate): turn an order into legs (Dijkstra paths) and totals (km, litres, cost, time).
// Distances are ASYMMETRIC, so A->B->C and C->B->A are different tours; all orders are tried.
#ifndef ROUTEPLANNER_H
#define ROUTEPLANNER_H

#include <iostream>
#include "CityMap.h"
#include "DynArray.h"
#include "LinkedList.h"
#include "FuelModel.h"
#include "NearbyGraph.h"

const int MAX_EXACT_STOPS = 8;   // 8! = 40,320 orders
const int MAX_TRACE_STOPS = 4;   // recursion tree is printed only for small trips

struct TripRequest {
    TripRequest();
    int start;              // place id where the trip starts
    int end;                // place id where a one-way trip ends (-1 for a round trip)
    bool roundTrip;         // true = come back to start
    DynArray<int> stops;    // places to visit, in the order the user typed them
    FuelSettings fuel;
};

struct Leg {
    int from;               // place id
    int to;                 // place id
    double km;              // shortest driving km (Dijkstra)
    DynArray<int> path;     // from, (places driven through), to
};

struct RouteResult {
    RouteResult();
    bool valid;             // false if no route was computed
    const char* method;     // "Exact (backtracking)", "Nearest neighbour", ...
    DynArray<int> order;    // stops in visiting order (start and end not included)
    LinkedList<Leg> legs;   // one leg per drive between consecutive points
    double totalKm;
    double litres;
    double cost;
    double minutes;
    long long recursiveCalls;   // exact search only: calls to backtrack()
    long long completeTours;    // exact search only: full orders that reached the end
    long long prunedBranches;   // exact search only: partial routes cut off
};

struct ComparisonRow {
    const char* label;      // which method
    double km;
    double litres;
    double cost;
    double minutes;
    double extraKm;         // km more than the exact best
    double extraCost;       // rupees more than the exact best (= money saved by the exact order)
    double extraPercent;    // % longer than the exact best
};

// Check the request; print every problem to errors. True if the trip can be planned.
bool validateTrip(const CityMap& map, const TripRequest& request, std::ostream& errors);

class RoutePlanner {
public:
    explicit RoutePlanner(const CityMap& map);
    ~RoutePlanner();
    RoutePlanner(const RoutePlanner& other) = delete;
    RoutePlanner& operator=(const RoutePlanner& other) = delete;

    bool prepare(const TripRequest& request, std::ostream& errors);  // validate + build the stop table
    const TripRequest& request() const;
    int pointCount() const;                     // start + stops (+ end)
    int placeOfPoint(int point) const;          // place id of a table row/column
    double tableKm(int fromPoint, int toPoint) const;  // shortest km between two points
    void printStopTable(std::ostream& out) const;

    RouteResult solveExact(std::ostream* trace = 0);   // backtracking; trace prints the recursion tree (<= 4 stops)
    RouteResult solveNearestNeighbour();
    RouteResult typedOrder();
    RouteResult zonePlan(const NearbyGraph& zones, DynArray<int>& zoneOfStop);  // zoneOfStop[i] = zone of order[i]
    RouteResult evaluate(const DynArray<int>& stopOrder, const char* method) const;  // order (place ids) -> legs + totals

private:
    const CityMap& map;
    TripRequest req;
    int stopCount;        // k
    int points;           // k + 1 (round trip) or k + 2 (one-way)
    int* pointPlace;      // point -> place id: 0 = start, 1..k = stops, k+1 = end
    double** table;       // table[a][b] = Dijkstra km from point a to point b

    // backtracking state
    bool* used;           // used[p] = stop point p is already in the current partial route
    int* current;         // current[d] = stop point chosen at depth d
    int* best;            // best complete order found so far
    double bestKm;
    long long calls;
    long long tours;
    long long pruned;

    void freeTable();
    void buildTable();
    int finishPoint() const;   // 0 for a round trip, k+1 for one-way
    void backtrack(int depth, int lastPoint, double kmSoFar, std::ostream* trace);
    void tryNextStop(int depth, int lastPoint, double kmSoFar, int p, std::ostream* trace);
    void finishTour(int lastPoint, double kmSoFar, std::ostream* trace);
    void nearestOrder(int fromPoint, DynArray<int>& candidates, DynArray<int>& orderOut) const;
};

// Exact vs nearest neighbour vs typed order, sorted by km (insertion sort).
void compareRoutes(const RouteResult& exact, const RouteResult& nearest, const RouteResult& typed,
                   const FuelSettings& fuel, DynArray<ComparisonRow>& rows);

#endif
