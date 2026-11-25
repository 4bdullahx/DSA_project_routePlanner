// MinHeap.cpp - binary min-heap stored in a DynArray.
#include "MinHeap.h"

// Put the new item in the next free slot (bottom of the tree), then sift it up.
void MinHeap::insert(int id, double key) {
    HeapItem item;
    item.id = id;
    item.key = key;
    items.add(item);
    siftUp(items.size() - 1);
}

// Take the root (smallest), move the last item to the root, then sift it down.
HeapItem MinHeap::extractMin() {
    HeapItem smallest = items.get(0);
    int last = items.size() - 1;
    items.set(0, items.get(last));
    items.removeLast();
    if (!items.isEmpty()) {
        siftDown(0);
    }
    return smallest;
}

// The root is always the smallest item.
HeapItem MinHeap::peekMin() const {
    return items.get(0);
}

// True when no items are stored.
bool MinHeap::isEmpty() const {
    return items.isEmpty();
}

// Number of items stored.
int MinHeap::size() const {
    return items.size();
}

// Remove every item.
void MinHeap::clear() {
    items.clear();
}

// Item at array index (index 0 is the root).
const HeapItem& MinHeap::itemAt(int index) const {
    return items.get(index);
}

// Swap the items at positions a and b.
void MinHeap::swapItems(int a, int b) {
    HeapItem temp = items.get(a);
    items.set(a, items.get(b));
    items.set(b, temp);
}

// While the item is smaller than its parent, swap it with the parent.
void MinHeap::siftUp(int index) {
    while (index > 0) {
        int parent = (index - 1) / 2;
        if (items.get(index).key < items.get(parent).key) {
            swapItems(index, parent);
            index = parent;
        } else {
            return;
        }
    }
}

// While a child is smaller than the item, swap it with the smaller child.
void MinHeap::siftDown(int index) {
    int n = items.size();
    while (true) {
        int left = 2 * index + 1;
        int right = 2 * index + 2;
        int smallest = index;
        if (left < n && items.get(left).key < items.get(smallest).key) {
            smallest = left;
        }
        if (right < n && items.get(right).key < items.get(smallest).key) {
            smallest = right;
        }
        if (smallest == index) {
            return;
        }
        swapItems(index, smallest);
        index = smallest;
    }
}

// Print the heap array in index order, e.g. [3:1.7, 9:2.3, 5:4.0].
void MinHeap::print(std::ostream& out) const {
    out << "[";
    for (int i = 0; i < items.size(); i++) {
        if (i > 0) {
            out << ", ";
        }
        out << items.get(i).id << ":" << items.get(i).key;
    }
    out << "]";
}
