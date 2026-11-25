// Sorting.cpp - bubble, insertion and merge sort on SortRecord arrays.
#include "Sorting.h"

// Compare by the chosen mode; equal values fall back to the id.
bool comesBefore(const SortRecord& a, const SortRecord& b, int mode) {
    if (mode == SORT_BY_GROUP_THEN_KEY && a.group != b.group) {
        return a.group < b.group;
    }
    if (a.key != b.key) {
        return a.key < b.key;
    }
    return a.id < b.id;
}

// Each pass bubbles the largest remaining item to the end.
// Stops early when a whole pass made no swap (already sorted).
long long bubbleSort(DynArray<SortRecord>& items, int mode) {
    long long comparisons = 0;
    int n = items.size();
    for (int pass = 0; pass < n - 1; pass++) {
        bool swapped = false;
        for (int i = 0; i < n - 1 - pass; i++) {
            comparisons++;
            if (comesBefore(items.get(i + 1), items.get(i), mode)) {
                SortRecord temp = items.get(i);
                items.set(i, items.get(i + 1));
                items.set(i + 1, temp);
                swapped = true;
            }
        }
        if (!swapped) {
            break;
        }
    }
    return comparisons;
}

// Take items[i], shift bigger items in the sorted part one place right, drop it in the gap.
long long insertionSort(DynArray<SortRecord>& items, int mode) {
    long long comparisons = 0;
    for (int i = 1; i < items.size(); i++) {
        SortRecord current = items.get(i);
        int j = i - 1;
        while (j >= 0) {
            comparisons++;
            if (!comesBefore(current, items.get(j), mode)) {
                break;
            }
            items.set(j + 1, items.get(j));
            j--;
        }
        items.set(j + 1, current);
    }
    return comparisons;
}

// Merge the sorted ranges [left, mid) and [mid, right) using temp, then copy back.
static void mergeRanges(DynArray<SortRecord>& items, SortRecord temp[], int left, int mid, int right,
                        int mode, long long& comparisons) {
    int i = left;
    int j = mid;
    int k = left;
    while (i < mid && j < right) {
        comparisons++;
        if (comesBefore(items.get(j), items.get(i), mode)) {
            temp[k++] = items.get(j++);   // right item strictly smaller: take it
        } else {
            temp[k++] = items.get(i++);   // take left item on ties (keeps the sort stable)
        }
    }
    while (i < mid) {
        temp[k++] = items.get(i++);
    }
    while (j < right) {
        temp[k++] = items.get(j++);
    }
    for (int x = left; x < right; x++) {
        items.set(x, temp[x]);
    }
}

// Recursively sort [left, right).
static void mergeSortRange(DynArray<SortRecord>& items, SortRecord temp[], int left, int right,
                           int mode, long long& comparisons) {
    if (right - left < 2) {
        return;   // 0 or 1 item is already sorted
    }
    int mid = (left + right) / 2;
    mergeSortRange(items, temp, left, mid, mode, comparisons);
    mergeSortRange(items, temp, mid, right, mode, comparisons);
    mergeRanges(items, temp, left, mid, right, mode, comparisons);
}

// One temporary array is shared by all the merges.
long long mergeSort(DynArray<SortRecord>& items, int mode) {
    long long comparisons = 0;
    int n = items.size();
    if (n < 2) {
        return 0;
    }
    SortRecord* temp = new SortRecord[n];
    mergeSortRange(items, temp, 0, n, mode, comparisons);
    delete[] temp;
    return comparisons;
}
