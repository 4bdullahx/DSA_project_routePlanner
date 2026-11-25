// MinHeap.h - our own binary min-heap / priority queue (replaces std::priority_queue).
// The heap is a complete binary tree stored in an array:
//   parent of i = (i - 1) / 2, left child = 2i + 1, right child = 2i + 2.
// Rule: every parent's key <= its children's keys, so the smallest key is at index 0.
// Used inside Dijkstra (nearest unvisited place), Prim's MST and "k nearest places".
#ifndef MINHEAP_H
#define MINHEAP_H

#include <iostream>
#include "DynArray.h"

struct HeapItem {
    int id;       // which place (or record) this item is about
    double key;   // priority: smaller key comes out first
};

class MinHeap {
public:
    void insert(int id, double key);  // add an item, then sift it up
    HeapItem extractMin();            // remove and return the smallest item (heap must not be empty)
    HeapItem peekMin() const;         // look at the smallest item
    bool isEmpty() const;             // true when the heap has no items
    int size() const;                 // number of items
    void clear();                     // remove every item
    const HeapItem& itemAt(int index) const;  // raw array access (for printing/tests)
    void print(std::ostream& out) const;      // print the array as [id:key, ...]

private:
    DynArray<HeapItem> items;
    void siftUp(int index);           // move item up while it is smaller than its parent
    void siftDown(int index);         // move item down while a child is smaller
    void swapItems(int a, int b);     // swap two array slots
};

#endif
