// CityMap.h - the directed driving graph of Lahore.
// Loads data/lahore_map.txt and stores the graph twice:
//   1. adjacency MATRIX: matrix[from][to] = driving km (dense, O(1) lookup)
//   2. adjacency LIST:   adjList[from] = linked list of Edge {to, km}
// The graph is DIRECTED: matrix[a][b] can differ from matrix[b][a] (one-way streets).
#ifndef CITYMAP_H
#define CITYMAP_H

#include <iostream>
#include <string>
#include "DynArray.h"
#include "LinkedList.h"
#include "Place.h"

const int EXPECTED_PLACES = 20;   // the file must have exactly this many places

// Find data/lahore_map.txt: tries `firstChoice` (may be 0), then data/, ../data/, ../../data/,
// then the source folder path given by CMake (LAHORE_MAP_FILE). Returns "" if none exists.
std::string findMapFile(const char* firstChoice);

struct Edge {
    int to;      // destination place id
    double km;   // weight of the edge
};

class CityMap {
public:
    CityMap();
    ~CityMap();
    CityMap(const CityMap& other) = delete;
    CityMap& operator=(const CityMap& other) = delete;

    bool loadFromFile(const char* path, std::ostream& log);  // read + validate; prints errors with line numbers
    bool isLoaded() const;                                   // true after a successful load

    int placeCount() const;                                  // number of places (20)
    const Place& place(int id) const;                        // place by id (row/column number)
    const std::string& nameOf(int id) const;                 // display name of a place
    int indexOf(const std::string& name) const;              // linear search by name, -1 if unknown
    int findPartial(const std::string& text) const;          // unique place whose name contains text, else -1
    double distance(int from, int to) const;                 // DIRECT driving km (matrix lookup)
    const LinkedList<Edge>& neighbours(int id) const;        // outgoing edges of a place (adjacency list)
    int directedEdgeCount() const;                           // number of from != to entries (380)

    long matrixBytes() const;                                // memory used by the matrix
    long listBytes() const;                                  // memory used by the adjacency lists
    void printMatrix(std::ostream& out) const;               // the 20 x 20 table
    void printAdjacencyList(std::ostream& out) const;        // place -> (to, km) -> ...
    void printMemoryComparison(std::ostream& out) const;     // matrix vs list bytes
    void asymmetryStats(double& averagePercent, int& pairsOver50) const;  // how different A->B and B->A are

private:
    DynArray<Place> places;
    double** matrix;              // matrix[from][to], made with new
    LinkedList<Edge>* adjList;    // array of linked lists, made with new[]
    int n;                        // number of places
    bool loaded;

    void freeMemory();
    void allocateMatrix(int size);
    void buildAdjacencyList();
    bool readPlaceLine(char* words[], int wordCount, int lineNo, std::ostream& log);
    bool readDistLine(char* words[], int wordCount, int lineNo, int distLineOf[], std::ostream& log);
    bool checkTable(const int distLineOf[], std::ostream& log);
};

#endif
