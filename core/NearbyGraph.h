// NearbyGraph.h - the UNDIRECTED "nearby places" graph (zones graph).
// Two places a and b are linked when min(dist(a,b), dist(b,a)) <= R km.
// Stored as an adjacency list. Edge weight = average of the two directions
// (only used by Prim's MST). DFS finds the zones (connected components),
// BFS finds the fewest "nearby hops" between two places.
#ifndef NEARBYGRAPH_H
#define NEARBYGRAPH_H

#include <iostream>
#include "CityMap.h"
#include "DynArray.h"
#include "LinkedList.h"

const double DEFAULT_RADIUS_KM = 2.0;
const double EPS_RADIUS = 1e-9;   // so that 2.0 <= 2.0 is true even with rounding

struct MstEdge {
    int from;
    int to;
    double km;   // symmetrised weight (average of both directions)
};

class NearbyGraph {
public:
    NearbyGraph();
    ~NearbyGraph();
    NearbyGraph(const NearbyGraph& other) = delete;
    NearbyGraph& operator=(const NearbyGraph& other) = delete;

    void build(const CityMap& map, double radiusKm);          // (re)build the graph for radius R
    int placeCount() const;                                   // number of places
    double radius() const;                                    // current R
    int edgeCount() const;                                    // number of undirected links
    const LinkedList<Edge>& neighbours(int id) const;         // places linked to id
    bool areLinked(int a, int b) const;                       // true if a-b is a link

    int findZonesRecursive(int zoneOf[]) const;               // DFS (recursive); returns number of zones
    int findZonesIterative(int zoneOf[]) const;               // DFS with our Stack; same answer
    void dfsOrderRecursive(int start, DynArray<int>& order) const;  // visiting order of recursive DFS
    void dfsOrderIterative(int start, DynArray<int>& order, std::ostream* trace = 0) const;
    int bfsHops(int from, int to, DynArray<int>& path, std::ostream* trace = 0) const;  // -1 if not connected
    double primMST(DynArray<MstEdge>& treeEdges) const;       // minimum spanning forest; returns total km

private:
    int n;
    double R;
    LinkedList<Edge>* adj;   // array of n lists
    void freeMemory();
    void addLink(int a, int b, double km);
    void dfsVisit(int place, int zone, int zoneOf[]) const;
    void dfsCollect(int place, bool visited[], DynArray<int>& order) const;
    void primFrom(int start, bool inTree[], DynArray<MstEdge>& treeEdges, double& total) const;
};

#endif
