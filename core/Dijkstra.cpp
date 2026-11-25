// Dijkstra.cpp - Dijkstra's algorithm with a hand-written min-heap.
#include "Dijkstra.h"
#include "Stack.h"

// Allocate the three arrays (one slot per place).
ShortestPaths::ShortestPaths(const CityMap& cityMap) : map(cityMap) {
    n = map.placeCount();
    src = -1;
    dist = new double[n];
    prev = new int[n];
    done = new bool[n];
}

// Free the arrays.
ShortestPaths::~ShortestPaths() {
    delete[] dist;
    delete[] prev;
    delete[] done;
}

// Print a distance, writing "inf" for places not reached yet.
static void printKm(std::ostream& out, double km) {
    if (km >= INFINITE_KM) {
        out << "inf";
    } else {
        out << km;
    }
}

// 1. dist[] = infinity, dist[source] = 0, push source into the heap.
// 2. Pop the nearest place u. If it is already done, skip it (old heap entry).
// 3. Mark u done and relax every edge u -> v (see relaxEdges).
// Instead of "decrease-key" we push a new entry and skip stale ones (lazy deletion).
void ShortestPaths::run(int source, std::ostream* trace) {
    src = source;
    for (int i = 0; i < n; i++) {
        dist[i] = INFINITE_KM;
        prev[i] = -1;
        done[i] = false;
    }
    dist[source] = 0.0;
    MinHeap heap;
    heap.insert(source, 0.0);
    int step = 0;
    while (!heap.isEmpty()) {
        HeapItem item = heap.extractMin();
        int u = item.id;
        if (done[u]) {
            if (trace) *trace << "  pop " << u << ":" << item.key << " is stale (already final), skip\n";
            continue;
        }
        done[u] = true;
        step++;
        if (trace) *trace << "Step " << step << ": pop " << u << " " << map.nameOf(u)
                          << " (" << dist[u] << " km) -> final\n";
        relaxEdges(u, heap, trace);
        if (trace) {
            *trace << "    heap: ";
            heap.print(*trace);
            *trace << "\n";
            printTable(*trace);
        }
    }
}

// For every edge u -> v: if going through u is shorter, update dist[v], prev[v] and push v.
void ShortestPaths::relaxEdges(int u, MinHeap& heap, std::ostream* trace) {
    for (ListNode<Edge>* node = map.neighbours(u).first(); node != 0; node = node->next) {
        int v = node->data.to;
        double candidate = dist[u] + node->data.km;
        if (!done[v] && candidate < dist[v] - EPS) {
            if (trace) {
                *trace << "    relax " << u << "->" << v << ": " << candidate << " < ";
                printKm(*trace, dist[v]);
                *trace << "\n";
            }
            dist[v] = candidate;
            prev[v] = u;
            heap.insert(v, candidate);
        }
    }
}

// Print dist[] (* = final) and prev[] in one compact block (used in trace mode).
void ShortestPaths::printTable(std::ostream& out) const {
    out << "    dist: ";
    for (int i = 0; i < n; i++) {
        out << i << "=";
        printKm(out, dist[i]);
        if (done[i]) {
            out << "*";
        }
        out << (i + 1 < n ? " " : "\n");
    }
    out << "    prev: ";
    for (int i = 0; i < n; i++) {
        out << i << "=" << prev[i] << (i + 1 < n ? " " : "\n");
    }
}

// Start place of the last run.
int ShortestPaths::source() const {
    return src;
}

// Shortest distance from the source to target.
double ShortestPaths::distanceTo(int target) const {
    return dist[target];
}

// Place before target on the shortest path.
int ShortestPaths::previousOf(int target) const {
    return prev[target];
}

// Walk prev[] from target back to the source, pushing each place on a stack.
// Popping the stack then gives the places in source -> target order.
void ShortestPaths::pathTo(int target, DynArray<int>& path) const {
    path.clear();
    Stack<int> stack;
    for (int v = target; v != -1; v = prev[v]) {
        stack.push(v);
    }
    while (!stack.isEmpty()) {
        path.add(stack.pop());
    }
}

// Run Dijkstra from every place and compare with the direct value.
int countShortcutPairs(const CityMap& map) {
    int count = 0;
    ShortestPaths sp(map);
    for (int a = 0; a < map.placeCount(); a++) {
        sp.run(a);
        for (int b = 0; b < map.placeCount(); b++) {
            if (a != b && sp.distanceTo(b) < map.distance(a, b) - EPS) {
                count++;
            }
        }
    }
    return count;
}
