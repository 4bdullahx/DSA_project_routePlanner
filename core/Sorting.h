// Sorting.h - hand-written bubble sort, insertion sort and merge sort.
// All three sort an array of SortRecord and all three are STABLE, so for the
// same input they give exactly the same output (the tests check this).
#ifndef SORTING_H
#define SORTING_H

#include "DynArray.h"

struct SortRecord {
    int id;        // what the record is about (place id, route number, ...)
    double key;    // main value to sort by (km, cost, ...)
    int group;     // second value, e.g. category (used by SORT_BY_GROUP_THEN_KEY)
};

enum SortMode {
    SORT_BY_KEY = 0,              // smallest key first
    SORT_BY_GROUP_THEN_KEY        // by group number, and inside a group by key
};

// True if a must come before b. Ties are broken by id so the order is always defined.
bool comesBefore(const SortRecord& a, const SortRecord& b, int mode);

// O(n^2): repeatedly swap neighbours that are in the wrong order. Returns comparisons made.
long long bubbleSort(DynArray<SortRecord>& items, int mode);

// O(n^2), fast on nearly sorted data: insert each item into the sorted part on its left.
long long insertionSort(DynArray<SortRecord>& items, int mode);

// O(n log n): split in half, sort each half recursively, merge the two sorted halves.
long long mergeSort(DynArray<SortRecord>& items, int mode);

#endif
