// Searching.cpp - distance list, linear vs binary search, k nearest with a heap.
#include "Searching.h"
#include "Dijkstra.h"
#include "MinHeap.h"

// Run Dijkstra once from start and store (id, km, category) for each other place.
void buildDistanceList(const CityMap& map, int start, DynArray<SortRecord>& records) {
    records.clear();
    ShortestPaths sp(map);
    sp.run(start);
    for (int i = 0; i < map.placeCount(); i++) {
        if (i == start) {
            continue;
        }
        SortRecord r;
        r.id = i;
        r.key = sp.distanceTo(i);
        r.group = map.place(i).category;
        records.add(r);
    }
}

// Check records one by one from the left.
int linearSearchFirstGreater(const DynArray<SortRecord>& sorted, double x, int& comparisons) {
    comparisons = 0;
    for (int i = 0; i < sorted.size(); i++) {
        comparisons++;
        if (sorted.get(i).key > x + EPS) {
            return i;
        }
    }
    return sorted.size();
}

// Keep a range [low, high) that must contain the answer and halve it each step.
// If the middle key is > x the answer is mid or to its left, otherwise it is to the right.
int binarySearchFirstGreater(const DynArray<SortRecord>& sorted, double x, int& comparisons) {
    comparisons = 0;
    int low = 0;
    int high = sorted.size();
    while (low < high) {
        int mid = (low + high) / 2;
        comparisons++;
        if (sorted.get(mid).key > x + EPS) {
            high = mid;
        } else {
            low = mid + 1;
        }
    }
    return low;
}

// Insert every place into a min-heap keyed by km, then extract the minimum k times.
void kNearest(const CityMap& map, int start, int k, DynArray<SortRecord>& result) {
    result.clear();
    DynArray<SortRecord> all;
    buildDistanceList(map, start, all);
    MinHeap heap;
    for (int i = 0; i < all.size(); i++) {
        heap.insert(i, all.get(i).key);   // heap id = position in `all`
    }
    for (int taken = 0; taken < k && !heap.isEmpty(); taken++) {
        result.add(all.get(heap.extractMin().id));
    }
}
