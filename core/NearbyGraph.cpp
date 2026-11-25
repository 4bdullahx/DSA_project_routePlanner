// NearbyGraph.cpp - undirected nearby graph: build, DFS, BFS, Prim.
#include "NearbyGraph.h"
#include "Stack.h"
#include "Queue.h"
#include "MinHeap.h"

// Empty graph.
NearbyGraph::NearbyGraph() {
    n = 0;
    R = DEFAULT_RADIUS_KM;
    adj = 0;
}

// Free the lists.
NearbyGraph::~NearbyGraph() {
    freeMemory();
}

// Delete the array of lists (each list deletes its own nodes).
void NearbyGraph::freeMemory() {
    delete[] adj;
    adj = 0;
    n = 0;
}

// Undirected: store the link in BOTH lists.
void NearbyGraph::addLink(int a, int b, double km) {
    Edge ab;
    ab.to = b;
    ab.km = km;
    adj[a].addBack(ab);
    Edge ba;
    ba.to = a;
    ba.km = km;
    adj[b].addBack(ba);
}

// Check every unordered pair once (b > a) and link it if the shorter direction is <= R.
void NearbyGraph::build(const CityMap& map, double radiusKm) {
    freeMemory();
    n = map.placeCount();
    R = radiusKm;
    adj = new LinkedList<Edge>[n];
    for (int a = 0; a < n; a++) {
        for (int b = a + 1; b < n; b++) {
            double ab = map.distance(a, b);
            double ba = map.distance(b, a);
            double shorter = ab < ba ? ab : ba;
            if (shorter <= R + EPS_RADIUS) {
                addLink(a, b, (ab + ba) / 2.0);
            }
        }
    }
}

// Number of places.
int NearbyGraph::placeCount() const {
    return n;
}

// Current radius R in km.
double NearbyGraph::radius() const {
    return R;
}

// Each undirected link is stored twice, so halve the total list length.
int NearbyGraph::edgeCount() const {
    int total = 0;
    for (int i = 0; i < n; i++) {
        total += adj[i].size();
    }
    return total / 2;
}

// Places linked to id.
const LinkedList<Edge>& NearbyGraph::neighbours(int id) const {
    return adj[id];
}

// Walk the list of a looking for b.
bool NearbyGraph::areLinked(int a, int b) const {
    for (ListNode<Edge>* node = adj[a].first(); node != 0; node = node->next) {
        if (node->data.to == b) {
            return true;
        }
    }
    return false;
}

// Recursive DFS: give place the zone number, then visit every unvisited neighbour.
void NearbyGraph::dfsVisit(int place, int zone, int zoneOf[]) const {
    zoneOf[place] = zone;
    for (ListNode<Edge>* node = adj[place].first(); node != 0; node = node->next) {
        if (zoneOf[node->data.to] == -1) {
            dfsVisit(node->data.to, zone, zoneOf);
        }
    }
}

// Start a new DFS from every place that has no zone yet; each DFS = one zone.
int NearbyGraph::findZonesRecursive(int zoneOf[]) const {
    for (int i = 0; i < n; i++) {
        zoneOf[i] = -1;
    }
    int zones = 0;
    for (int i = 0; i < n; i++) {
        if (zoneOf[i] == -1) {
            dfsVisit(i, zones, zoneOf);
            zones++;
        }
    }
    return zones;
}

// Same as findZonesRecursive but the recursion is replaced by our Stack.
int NearbyGraph::findZonesIterative(int zoneOf[]) const {
    for (int i = 0; i < n; i++) {
        zoneOf[i] = -1;
    }
    int zones = 0;
    Stack<int> stack;
    for (int i = 0; i < n; i++) {
        if (zoneOf[i] != -1) {
            continue;
        }
        zoneOf[i] = zones;
        stack.push(i);
        while (!stack.isEmpty()) {
            int place = stack.pop();
            for (ListNode<Edge>* node = adj[place].first(); node != 0; node = node->next) {
                if (zoneOf[node->data.to] == -1) {
                    zoneOf[node->data.to] = zones;
                    stack.push(node->data.to);
                }
            }
        }
        zones++;
    }
    return zones;
}

// Recursive DFS that records the order places are first visited.
void NearbyGraph::dfsCollect(int place, bool visited[], DynArray<int>& order) const {
    visited[place] = true;
    order.add(place);
    for (ListNode<Edge>* node = adj[place].first(); node != 0; node = node->next) {
        if (!visited[node->data.to]) {
            dfsCollect(node->data.to, visited, order);
        }
    }
}

// Visiting order of recursive DFS from start (only start's zone is visited).
void NearbyGraph::dfsOrderRecursive(int start, DynArray<int>& order) const {
    order.clear();
    bool* visited = new bool[n];
    for (int i = 0; i < n; i++) {
        visited[i] = false;
    }
    dfsCollect(start, visited, order);
    delete[] visited;
}

// Print the stack from top to bottom (trace mode).
static void printStack(std::ostream& out, const Stack<int>& stack) {
    out << "    stack (top first): [";
    for (const StackNode<int>* node = stack.topNode(); node != 0; node = node->below) {
        out << node->data << (node->below ? " " : "");
    }
    out << "]\n";
}

// Iterative DFS: pop a place, visit it if new, push its neighbours in reverse list
// order so they come out in list order (same order as the recursive version).
void NearbyGraph::dfsOrderIterative(int start, DynArray<int>& order, std::ostream* trace) const {
    order.clear();
    bool* visited = new bool[n];
    for (int i = 0; i < n; i++) {
        visited[i] = false;
    }
    Stack<int> stack;
    stack.push(start);
    while (!stack.isEmpty()) {
        int place = stack.pop();
        if (visited[place]) {
            continue;
        }
        visited[place] = true;
        order.add(place);
        DynArray<int> next;
        for (ListNode<Edge>* node = adj[place].first(); node != 0; node = node->next) {
            next.add(node->data.to);
        }
        for (int i = next.size() - 1; i >= 0; i--) {
            if (!visited[next.get(i)]) {
                stack.push(next.get(i));
            }
        }
        if (trace) {
            *trace << "  visit " << place;
            printStack(*trace, stack);
        }
    }
    delete[] visited;
}

// BFS from `from`; stops when `to` is reached. Hops = number of links on the path.
// path receives from ... to (rebuilt from parent[] with a Stack). Returns -1 if unreachable.
int NearbyGraph::bfsHops(int from, int to, DynArray<int>& path, std::ostream* trace) const {
    path.clear();
    int* parent = new int[n];
    int* hops = new int[n];
    for (int i = 0; i < n; i++) {
        parent[i] = -1;
        hops[i] = -1;
    }
    Queue<int> queue;
    hops[from] = 0;
    queue.enqueue(from);
    while (!queue.isEmpty() && hops[to] == -1) {
        int place = queue.dequeue();
        if (trace) *trace << "  dequeue " << place << " (hops " << hops[place] << "), enqueue:";
        for (ListNode<Edge>* node = adj[place].first(); node != 0; node = node->next) {
            int next = node->data.to;
            if (hops[next] == -1) {
                hops[next] = hops[place] + 1;
                parent[next] = place;
                queue.enqueue(next);
                if (trace) *trace << " " << next;
            }
        }
        if (trace) *trace << "\n";
    }
    int answer = hops[to];
    if (answer != -1) {
        Stack<int> stack;
        for (int v = to; v != -1; v = parent[v]) {
            stack.push(v);
        }
        while (!stack.isEmpty()) {
            path.add(stack.pop());
        }
    }
    delete[] parent;
    delete[] hops;
    return answer;
}

// Prim from one start place: grow a tree by always adding the cheapest link
// that joins a tree place to a non-tree place (cheapest link found with the MinHeap).
void NearbyGraph::primFrom(int start, bool inTree[], DynArray<MstEdge>& treeEdges, double& total) const {
    int* parent = new int[n];
    double* best = new double[n];
    for (int i = 0; i < n; i++) {
        parent[i] = -1;
        best[i] = 1e18;
    }
    MinHeap heap;
    best[start] = 0.0;
    heap.insert(start, 0.0);
    while (!heap.isEmpty()) {
        int u = heap.extractMin().id;
        if (inTree[u]) {
            continue;   // stale heap entry
        }
        inTree[u] = true;
        if (parent[u] != -1) {
            MstEdge e;
            e.from = parent[u];
            e.to = u;
            e.km = best[u];
            treeEdges.add(e);
            total += best[u];
        }
        for (ListNode<Edge>* node = adj[u].first(); node != 0; node = node->next) {
            int v = node->data.to;
            if (!inTree[v] && node->data.km < best[v]) {
                best[v] = node->data.km;
                parent[v] = u;
                heap.insert(v, best[v]);
            }
        }
    }
    delete[] parent;
    delete[] best;
}

// The nearby graph may have several zones, so we get one tree per zone (a spanning forest).
double NearbyGraph::primMST(DynArray<MstEdge>& treeEdges) const {
    treeEdges.clear();
    bool* inTree = new bool[n];
    for (int i = 0; i < n; i++) {
        inTree[i] = false;
    }
    double total = 0.0;
    for (int i = 0; i < n; i++) {
        if (!inTree[i]) {
            primFrom(i, inTree, treeEdges, total);
        }
    }
    delete[] inTree;
    return total;
}
