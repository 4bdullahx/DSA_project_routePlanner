// core_tests.cpp - plain console tests for core/ (no test framework).
// Each check prints PASS or FAIL. Distances are compared with a tolerance of 0.1 km.
// Exit code 0 = all checks passed.
#include <iostream>
#include <fstream>
#include <cmath>
#include <chrono>
#include <cstdio>
#include "../core/CityMap.h"
#include "../core/Dijkstra.h"
#include "../core/NearbyGraph.h"
#include "../core/RoutePlanner.h"
#include "../core/MinHeap.h"
#include "../core/AVLTree.h"
#include "../core/Sorting.h"
#include "../core/Searching.h"
#include "../core/Benchmark.h"
#include "../core/StopSelection.h"
#include "../core/Stack.h"
#include "../core/Queue.h"
#include "../core/TextUtils.h"

const double TOLERANCE_KM = 0.1;
static int passed = 0;
static int failed = 0;

// Record one check.
static void check(bool ok, const char* what) {
    if (ok) {
        passed++;
        std::cout << "  PASS  " << what << "\n";
    } else {
        failed++;
        std::cout << "  FAIL  " << what << "\n";
    }
}

// Check a distance and show the actual value.
static void checkKm(double actual, double expected, const char* what) {
    std::cout.setf(std::ios::fixed);
    std::cout.precision(1);
    bool ok = std::fabs(actual - expected) <= TOLERANCE_KM + 1e-9;
    check(ok, what);
    if (!ok) {
        std::cout << "        expected " << expected << " km, got " << actual << " km\n";
    }
}

// Place id by name; aborts the test run if the name is wrong (a bug in the test itself).
static int id(const CityMap& map, const char* name) {
    int result = map.indexOf(name);
    if (result == -1) {
        std::cout << "  TEST ERROR: unknown place name '" << name << "'\n";
        failed++;
    }
    return result;
}

// True if `order` holds exactly these names in this order.
static bool orderIs(const CityMap& map, const DynArray<int>& order, const char* names[], int count) {
    if (order.size() != count) return false;
    for (int i = 0; i < count; i++) {
        if (order.get(i) != map.indexOf(names[i])) return false;
    }
    return true;
}

// Print an order of place ids (used when a check fails, to help debugging).
static void showOrder(const CityMap& map, const DynArray<int>& order) {
    std::cout << "        order:";
    for (int i = 0; i < order.size(); i++) std::cout << " [" << map.nameOf(order.get(i)) << "]";
    std::cout << "\n";
}

// Test 1: loading and basic table facts.
static void testLoad(const CityMap& map) {
    std::cout << "Test 1: map loading\n";
    check(map.placeCount() == 20, "20 places loaded");
    check(map.directedEdgeCount() == 380, "380 directed distances (adjacency list)");
    bool diagonalZero = true;
    for (int i = 0; i < map.placeCount(); i++) {
        if (map.distance(i, i) != 0.0) diagonalZero = false;
    }
    check(diagonalZero, "diagonal is 0");
    check(map.indexOf("minar-e-pakistan") == map.indexOf("Minar_e_Pakistan"), "name lookup ignores case/underscore/dash");
    check(map.indexOf("Nowhere") == -1, "unknown name gives -1");
}

// Write a small file and check that the loader rejects it.
static void expectLoadFailure(const char* content, const char* what) {
    const char* path = "core_tests_bad_map.txt";
    std::ofstream file(path);
    file << content;
    file.close();
    CityMap bad;
    std::ostream silent(0);   // stream with no buffer: discards the error text
    check(!bad.loadFromFile(path, silent), what);
    std::remove(path);
}

// Loader validation.
static void testLoaderErrors() {
    std::cout << "Test 1b: loader rejects bad files\n";
    expectLoadFailure("PLACE A heritage 1 2\nDIST A 0.0\n", "too few PLACE lines");
    expectLoadFailure("PLACE A castle 1 2\n", "unknown category");
    expectLoadFailure("DIST Nowhere 0.0\n", "DIST before PLACE lines");
    CityMap missing;
    std::ostream silent(0);
    check(!missing.loadFromFile("no_such_file.txt", silent), "missing file");
}

// Test 2: asymmetry of direct values.
static void testDirect(const CityMap& map) {
    std::cout << "Test 2: direct distances keep their direction\n";
    int fort = id(map, "Lahore Fort");
    int badshahi = id(map, "Badshahi Mosque");
    checkKm(map.distance(fort, badshahi), 3.3, "Lahore Fort -> Badshahi Mosque = 3.3 km");
    checkKm(map.distance(badshahi, fort), 2.1, "Badshahi Mosque -> Lahore Fort = 2.1 km");
    double averagePercent = 0.0;
    int over50 = 0;
    map.asymmetryStats(averagePercent, over50);
    check(averagePercent > 11.5 && averagePercent < 12.5 && over50 > 0,
          "directions differ by about 12% on average, some pairs by more than 50%");
    check(map.findPartial("zoo") == map.indexOf("Lahore Zoo") && map.findPartial("mosque") == -1,
          "partial name: 'zoo' is unique, 'mosque' is ambiguous");
}

// Tests 3 and 4: Dijkstra finds shortcuts through other places.
static void testDijkstra(const CityMap& map) {
    std::cout << "Test 3/4: Dijkstra\n";
    ShortestPaths sp(map);
    DynArray<int> path;
    int food = id(map, "Food Street");
    int delhi = id(map, "Delhi Gate");
    sp.run(food);
    sp.pathTo(delhi, path);
    checkKm(sp.distanceTo(delhi), 6.6, "Food Street -> Delhi Gate = 6.6 km");
    checkKm(map.distance(food, delhi), 7.5, "  (direct value is 7.5 km)");
    const char* via1[] = {"Food Street", "Badshahi Mosque", "Delhi Gate"};
    check(orderIs(map, path, via1, 3), "  path goes via Badshahi Mosque");
    sp.run(delhi);
    checkKm(sp.distanceTo(food), 3.4, "Delhi Gate -> Food Street = 3.4 km");

    int airport = id(map, "Allama Iqbal Airport");
    int gaddafi = id(map, "Gaddafi Stadium");
    sp.run(airport);
    sp.pathTo(gaddafi, path);
    checkKm(sp.distanceTo(gaddafi), 9.6, "Airport -> Gaddafi Stadium = 9.6 km");
    checkKm(map.distance(airport, gaddafi), 10.8, "  (direct value is 10.8 km)");
    const char* via2[] = {"Allama Iqbal Airport", "MM Alam Road", "Gaddafi Stadium"};
    check(orderIs(map, path, via2, 3), "  path goes via MM Alam Road");
    check(countShortcutPairs(map) == 62, "62 ordered pairs have a shorter route via another place");
}

// Fill a trip request from names.
static void makeTrip(const CityMap& map, TripRequest& trip, const char* start, const char* end,
                     const char* stops[], int count) {
    trip.start = id(map, start);
    trip.roundTrip = (end == 0);
    trip.end = end ? id(map, end) : -1;
    trip.stops.clear();
    for (int i = 0; i < count; i++) trip.stops.add(id(map, stops[i]));
}

// Test 5: round trip with four stops.
static void testRoundTrip(const CityMap& map) {
    std::cout << "Test 5: round trip from Lahore Fort, 4 stops\n";
    const char* stops[] = {"Badshahi Mosque", "Anarkali Bazaar", "Liberty Market", "Packages Mall"};
    TripRequest trip;
    makeTrip(map, trip, "Lahore Fort", 0, stops, 4);
    RoutePlanner planner(map);
    check(planner.prepare(trip, std::cout), "trip is valid");
    RouteResult exact = planner.solveExact();
    RouteResult nearest = planner.solveNearestNeighbour();
    RouteResult typed = planner.typedOrder();
    checkKm(exact.totalKm, 42.0, "exact best = 42.0 km");
    const char* best[] = {"Badshahi Mosque", "Liberty Market", "Packages Mall", "Anarkali Bazaar"};
    bool orderOk = orderIs(map, exact.order, best, 4);
    check(orderOk, "  order Badshahi -> Liberty -> Packages -> Anarkali");
    if (!orderOk) showOrder(map, exact.order);
    checkKm(typed.totalKm, 43.2, "order as typed = 43.2 km");
    checkKm(nearest.totalKm, 43.2, "nearest neighbour = 43.2 km");
}

// Test 6: one-way trip.
static void testOneWay(const CityMap& map) {
    std::cout << "Test 6: one-way Railway Station -> Lahore Fort, 3 stops\n";
    const char* stops[] = {"Lahore Museum", "Food Street", "Minar-e-Pakistan"};
    TripRequest trip;
    makeTrip(map, trip, "Railway Station", "Lahore Fort", stops, 3);
    RoutePlanner planner(map);
    check(planner.prepare(trip, std::cout), "trip is valid");
    RouteResult exact = planner.solveExact();
    checkKm(exact.totalKm, 10.9, "exact best = 10.9 km");
    const char* best[] = {"Lahore Museum", "Minar-e-Pakistan", "Food Street"};
    bool orderOk = orderIs(map, exact.order, best, 3);
    check(orderOk, "  order Lahore Museum -> Minar-e-Pakistan -> Food Street");
    if (!orderOk) showOrder(map, exact.order);
}

// Test 7: eight stops, timing.
static void testEightStops(const CityMap& map) {
    std::cout << "Test 7: round trip from Lahore Fort, 8 stops\n";
    const char* stops[] = {"Liberty Market", "Packages Mall", "Emporium Mall", "Shalimar Gardens",
                           "Lahore Zoo", "Gaddafi Stadium", "Data Darbar", "MM Alam Road"};
    TripRequest trip;
    makeTrip(map, trip, "Lahore Fort", 0, stops, 8);
    RoutePlanner planner(map);
    check(planner.prepare(trip, std::cout), "trip is valid");
    std::chrono::steady_clock::time_point t0 = std::chrono::steady_clock::now();
    RouteResult exact = planner.solveExact();
    std::chrono::steady_clock::time_point t1 = std::chrono::steady_clock::now();
    double seconds = std::chrono::duration<double>(t1 - t0).count();
    RouteResult nearest = planner.solveNearestNeighbour();
    checkKm(exact.totalKm, 67.5, "exact best = 67.5 km");
    checkKm(nearest.totalKm, 69.6, "nearest neighbour = 69.6 km");
    check(seconds < 2.0, "exact search finishes in under 2 seconds");
    std::cout << "        (" << seconds * 1000.0 << " ms, " << exact.recursiveCalls << " calls, "
              << exact.completeTours << " complete tours, " << exact.prunedBranches << " pruned)\n";
}

// Test: validation catches bad input.
static void testValidation(const CityMap& map) {
    std::cout << "Test 6b: input validation\n";
    std::ostream silent(0);
    RoutePlanner planner(map);
    const char* dup[] = {"Lahore Zoo", "Lahore Zoo"};
    TripRequest t1;
    makeTrip(map, t1, "Lahore Fort", 0, dup, 2);
    check(!planner.prepare(t1, silent), "duplicate stop rejected");
    const char* one[] = {"Lahore Zoo"};
    TripRequest t2;
    makeTrip(map, t2, "Lahore Fort", "Lahore Fort", one, 1);
    check(!planner.prepare(t2, silent), "one-way with start = end rejected");
    TripRequest t3;
    makeTrip(map, t3, "Lahore Fort", 0, one, 1);
    t3.fuel.kmPerLitre = 0.0;
    check(!planner.prepare(t3, silent), "zero fuel economy rejected");
    TripRequest t4;
    makeTrip(map, t4, "Lahore Fort", 0, one, 1);
    t4.stops.add(-1);
    check(!planner.prepare(t4, silent), "unknown place rejected");
    TripRequest t5;
    t5.start = 0;
    for (int i = 1; i <= 9; i++) t5.stops.add(i);
    check(!planner.prepare(t5, silent), "more than 8 stops rejected");
}

// Test 8: the ten zones at R = 2 km.
static void testZones(const CityMap& map) {
    std::cout << "Test 8: zones of the nearby graph at R = 2 km\n";
    NearbyGraph graph;
    graph.build(map, 2.0);
    int zoneOf[EXPECTED_PLACES];
    int zones = graph.findZonesRecursive(zoneOf);
    check(zones == 10, "10 zones");
    const char* groups[10][5] = {
        {"Allama Iqbal Airport"}, {"Gaddafi Stadium", "Liberty Market", "MM Alam Road"},
        {"Packages Mall"}, {"Emporium Mall"}, {"Fortress Stadium"}, {"Lahore Zoo"},
        {"Railway Station", "Delhi Gate", "Lakshmi Chowk"},
        {"Anarkali Bazaar", "Data Darbar", "Lahore Museum"},
        {"Wazir Khan Mosque", "Badshahi Mosque", "Food Street", "Minar-e-Pakistan", "Lahore Fort"},
        {"Shalimar Gardens"}};
    int sizes[10] = {1, 3, 1, 1, 1, 1, 3, 3, 5, 1};
    bool allMatch = true;
    for (int g = 0; g < 10; g++) {
        int zone = zoneOf[map.indexOf(groups[g][0])];
        int membersInZone = 0;
        for (int i = 0; i < map.placeCount(); i++) if (zoneOf[i] == zone) membersInZone++;
        if (membersInZone != sizes[g]) allMatch = false;
        for (int m = 0; m < sizes[g]; m++) if (zoneOf[map.indexOf(groups[g][m])] != zone) allMatch = false;
    }
    check(allMatch, "zones match the list in the PRD");
    int zoneOf2[EXPECTED_PLACES];
    graph.findZonesIterative(zoneOf2);
    bool same = true;
    for (int i = 0; i < map.placeCount(); i++) if (zoneOf[i] != zoneOf2[i]) same = false;
    check(same, "iterative DFS (stack) gives the same zones");
    DynArray<int> a, b, path;
    graph.dfsOrderRecursive(map.indexOf("Lahore Fort"), a);
    graph.dfsOrderIterative(map.indexOf("Lahore Fort"), b);
    bool sameOrder = a.size() == b.size();
    for (int i = 0; sameOrder && i < a.size(); i++) if (a.get(i) != b.get(i)) sameOrder = false;
    check(sameOrder, "recursive and iterative DFS visit in the same order");
    int hops = graph.bfsHops(map.indexOf("Lahore Fort"), map.indexOf("Wazir Khan Mosque"), path);
    check(hops >= 1 && path.size() == hops + 1, "BFS finds hops inside a zone");
    check(graph.bfsHops(map.indexOf("Lahore Fort"), map.indexOf("Lahore Zoo"), path) == -1,
          "BFS returns -1 between different zones");
    DynArray<MstEdge> tree;
    graph.primMST(tree);
    check(tree.size() == map.placeCount() - zones, "Prim spanning forest has n - zones edges");
}

// Test 9a: heap.
static void testHeap() {
    std::cout << "Test 9: data structures, sorting and searching\n";
    MinHeap heap;
    unsigned int seed = 7;
    for (int i = 0; i < 200; i++) heap.insert(i, (nextRandom(seed) % 1000) / 10.0);
    double last = -1.0;
    bool sorted = true;
    int popped = 0;
    while (!heap.isEmpty()) {
        HeapItem item = heap.extractMin();
        if (item.key < last) sorted = false;
        last = item.key;
        popped++;
    }
    check(sorted && popped == 200, "heap pops 200 items in sorted order");
}

// Test 9b: AVL tree with the 20 names inserted alphabetically (worst case for a plain BST).
static void testAVL(const CityMap& map) {
    DynArray<int> ids;
    AVLTree byName;
    for (int i = 0; i < map.placeCount(); i++) byName.insert(map.nameOf(i), i);
    byName.inOrder(ids);
    AVLTree tree;
    for (int i = 0; i < ids.size(); i++) tree.insert(map.nameOf(ids.get(i)), ids.get(i));
    check(tree.size() == 20, "AVL holds 20 names");
    check(tree.isBalanced(), "AVL balanced after inserting names in alphabetical order");
    check(tree.height() <= 5, "AVL height <= 5 for 20 names");
    check(tree.find("badshahi mosque") == map.indexOf("Badshahi Mosque"), "AVL lookup by typed name");
    check(tree.find("Gulberg") == -1, "AVL lookup of unknown name gives -1");
    bool alphabetical = true;
    for (int i = 1; i < ids.size(); i++) if (!(makeKey(map.nameOf(ids.get(i - 1))) < makeKey(map.nameOf(ids.get(i))))) alphabetical = false;
    check(alphabetical, "AVL in-order walk is alphabetical");
}

// Test 9c: all sorts agree, on several sizes and both modes.
static void testSorts() {
    bool allSame = true;
    bool allSorted = true;
    int sizes[] = {0, 1, 2, 17, 300};
    for (int s = 0; s < 5; s++) {
        for (int mode = 0; mode < 2; mode++) {
            DynArray<SortRecord> a, b, c;
            makeRandomRecords(a, sizes[s], 100 + s);
            b = a;
            c = a;
            bubbleSort(a, mode);
            insertionSort(b, mode);
            mergeSort(c, mode);
            for (int i = 0; i < a.size(); i++) {
                if (a.get(i).id != b.get(i).id || b.get(i).id != c.get(i).id) allSame = false;
                if (i > 0 && comesBefore(a.get(i), a.get(i - 1), mode)) allSorted = false;
            }
        }
    }
    check(allSame, "bubble, insertion and merge sort give the same output");
    check(allSorted, "the output is sorted");
}

// Test 9d: binary search agrees with linear search for many X values and starts.
static void testSearch(const CityMap& map) {
    bool agree = true;
    for (int start = 0; start < map.placeCount(); start++) {
        DynArray<SortRecord> list;
        buildDistanceList(map, start, list);
        mergeSort(list, SORT_BY_KEY);
        for (int x10 = 0; x10 <= 250; x10++) {
            int c1 = 0, c2 = 0;
            double x = x10 / 10.0;
            if (linearSearchFirstGreater(list, x, c1) != binarySearchFirstGreater(list, x, c2)) agree = false;
        }
    }
    check(agree, "binary search agrees with linear search (20 starts x 251 values)");
    DynArray<SortRecord> nearest;
    kNearest(map, map.indexOf("Lahore Fort"), 3, nearest);
    check(nearest.size() == 3 && nearest.get(0).id == map.indexOf("Food Street"), "k nearest (heap): Food Street is closest to Lahore Fort");
}

// Stack, queue, dynamic array and undo.
static void testLinear() {
    DynArray<int> arr;
    for (int i = 0; i < 100; i++) arr.add(i);
    check(arr.size() == 100 && arr.capacity() == 128 && arr.get(99) == 99, "DynArray doubles 4->8->...->128");
    Stack<int> st;
    Queue<int> q;
    for (int i = 1; i <= 3; i++) { st.push(i); q.enqueue(i); }
    check(st.pop() == 3 && q.dequeue() == 1, "stack is LIFO, queue is FIFO");
    StopSelection sel;
    sel.add(5);
    sel.add(7);
    sel.add(9);
    sel.remove(9);
    check(sel.undoLast() == 7 && sel.size() == 1 && sel.stops().get(0) == 5, "undo removes the last added stop still chosen");
}

// Run every test and print a summary.
int main(int argc, char* argv[]) {
    std::string path = findMapFile(argc > 1 ? argv[1] : 0);
    CityMap map;
    if (path.empty() || !map.loadFromFile(path.c_str(), std::cout)) {
        std::cout << "Cannot load the map file. Pass its path as the first argument.\n";
        return 1;
    }
    testLoad(map);
    testLoaderErrors();
    testDirect(map);
    testDijkstra(map);
    testRoundTrip(map);
    testOneWay(map);
    testValidation(map);
    testEightStops(map);
    testZones(map);
    testHeap();
    testAVL(map);
    testSorts();
    testSearch(map);
    testLinear();
    std::cout << "\n" << passed << " passed, " << failed << " failed\n";
    return failed == 0 ? 0 : 1;
}
