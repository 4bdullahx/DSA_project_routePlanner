// Dijkstra.h - shortest driving distance on the DIRECTED driving graph.
// Because OSRM gives the fastest route, the direct table value is sometimes LONGER
// than going through another place, so we always run Dijkstra on the table.
#ifndef DIJKSTRA_H
#define DIJKSTRA_H

#include <iostream>
#include "CityMap.h"
#include "DynArray.h"
#include "MinHeap.h"

const double EPS = 1e-9;          // tolerance when comparing sums of doubles
const double INFINITE_KM = 1e18;  // "not reached yet"

class ShortestPaths {
public:
    explicit ShortestPaths(const CityMap& map);
    ~ShortestPaths();
    ShortestPaths(const ShortestPaths& other) = delete;
    ShortestPaths& operator=(const ShortestPaths& other) = delete;

    void run(int source, std::ostream* trace = 0);  // Dijkstra with our MinHeap; trace prints every step
    int source() const;                             // the place run() started from
    double distanceTo(int target) const;            // shortest km from source to target
    int previousOf(int target) const;               // place just before target on the best path (-1 for source)
    void pathTo(int target, DynArray<int>& path) const;  // source ... target, rebuilt with a Stack

private:
    const CityMap& map;
    int n;
    int src;
    double* dist;   // dist[v]  = best km found so far from src to v
    int* prev;      // prev[v]  = place before v on that best path
    bool* done;     // done[v]  = true once v has been taken out of the heap (final)
    void relaxEdges(int u, MinHeap& heap, std::ostream* trace);  // try to improve every neighbour of u
    void printTable(std::ostream& out) const;                    // dist[] and prev[] for trace mode
};

// Number of ordered pairs (a, b) where Dijkstra is shorter than the direct table value.
int countShortcutPairs(const CityMap& map);

#endif
