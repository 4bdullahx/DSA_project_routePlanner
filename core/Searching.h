// Searching.h - "places within X km" queries.
// buildDistanceList gives every place with its shortest driving km from a start
// place. After sorting it by km, binary search finds the first place farther
// than X km in O(log n); linear search does the same in O(n) for comparison.
#ifndef SEARCHING_H
#define SEARCHING_H

#include "CityMap.h"
#include "Sorting.h"

// records = (place id, shortest km from start (Dijkstra), category) for every other place. Unsorted.
void buildDistanceList(const CityMap& map, int start, DynArray<SortRecord>& records);

// Index of the first record with key > x, or size() if none. sorted must be sorted by key.
int linearSearchFirstGreater(const DynArray<SortRecord>& sorted, double x, int& comparisons);
int binarySearchFirstGreater(const DynArray<SortRecord>& sorted, double x, int& comparisons);

// The k places closest to start: put all places in a MinHeap, pop k times.
void kNearest(const CityMap& map, int start, int k, DynArray<SortRecord>& result);

#endif
