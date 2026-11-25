// Report.cpp - text output for routes, comparisons, zones and searches.
#include "Report.h"
#include "Dijkstra.h"
#include "Searching.h"
#include "Sorting.h"

// Write text and then spaces up to `width` characters.
static void padRight(std::ostream& out, const std::string& text, int width) {
    out << text;
    for (int i = (int)text.size(); i < width; i++) {
        out << ' ';
    }
}

// Write a number in a column of `width` characters with `decimals` decimals.
static void number(std::ostream& out, double value, int width, int decimals) {
    out.precision(decimals);
    out.width(width);
    out << value;
    out.precision(1);
}

// Use fixed notation with 1 decimal everywhere.
static void fixedFormat(std::ostream& out) {
    out.setf(std::ios::fixed);
    out.precision(1);
}

// Minutes -> "1 h 41 min" or "18 min".
void printTime(std::ostream& out, double minutes) {
    int total = (int)(minutes + 0.5);
    if (total >= 60) {
        out << total / 60 << " h " << total % 60 << " min";
    } else {
        out << total << " min";
    }
}

// "A -> B -> C" for a list of place ids.
static void printPath(std::ostream& out, const CityMap& map, const DynArray<int>& path) {
    for (int i = 0; i < path.size(); i++) {
        if (i > 0) {
            out << " -> ";
        }
        out << map.nameOf(path.get(i));
    }
}

// One line per leg; a leg that drives through another listed place shows the full path.
static void printLegs(std::ostream& out, const CityMap& map, const RouteResult& route) {
    int legNo = 1;
    for (ListNode<Leg>* node = route.legs.first(); node != 0; node = node->next) {
        const Leg& leg = node->data;
        out << "  ";
        out.width(2);
        out << legNo++ << ". ";
        padRight(out, map.nameOf(leg.from) + " -> " + map.nameOf(leg.to), 44);
        out.width(5);
        out << leg.km << " km";
        if (leg.path.size() > 2) {
            out << "   via: ";
            printPath(out, map, leg.path);
            out << "  (direct table value " << map.distance(leg.from, leg.to) << " km)";
        }
        out << "\n";
    }
}

// Visiting order, legs and totals.
void printRoute(std::ostream& out, const CityMap& map, const RouteResult& route) {
    fixedFormat(out);
    out << route.method << "\n";
    out << "  Visiting order: ";
    DynArray<int> stops;
    stops.add(route.legs.first()->data.from);
    for (ListNode<Leg>* node = route.legs.first(); node != 0; node = node->next) {
        stops.add(node->data.to);
    }
    printPath(out, map, stops);
    out << "\n";
    printLegs(out, map, route);
    out << "  Total: " << route.totalKm << " km, ";
    out.precision(2);
    out << route.litres << " litres, ";
    out.precision(0);
    out << "Rs " << route.cost << ", about ";
    out.precision(1);
    printTime(out, route.minutes);
    out << " driving\n";
    if (route.recursiveCalls > 0) {
        out << "  Search: " << route.recursiveCalls << " recursive calls, " << route.completeTours
            << " complete tours checked, " << route.prunedBranches << " branches pruned\n";
    }
}

// Table of the three methods, sorted by km, with the extra cost compared with the exact best.
void printComparison(std::ostream& out, const DynArray<ComparisonRow>& rows) {
    fixedFormat(out);
    out << "Comparison (sorted by distance):\n";
    out << "  Method                          km   litres   cost(Rs)    time     extra km  extra Rs  extra %\n";
    for (int i = 0; i < rows.size(); i++) {
        const ComparisonRow& r = rows.get(i);
        out << "  ";
        padRight(out, r.label, 28);
        number(out, r.km, 8, 1);
        number(out, r.litres, 9, 2);
        number(out, r.cost, 11, 0);
        out << "    ";
        printTime(out, r.minutes);
        number(out, r.extraKm, 12, 1);
        number(out, r.extraCost, 10, 0);
        number(out, r.extraPercent, 8, 1);
        out << "\n";
    }
    out << "  ('extra Rs' = money saved by driving the exact best order instead.)\n";
}

// Stops listed zone by zone.
void printZonePlan(std::ostream& out, const CityMap& map, const RouteResult& route,
                   const DynArray<int>& zoneOfStop) {
    fixedFormat(out);
    out << "Suggested day plan, grouped by zone:\n";
    int lastZone = -1;
    for (int i = 0; i < route.order.size(); i++) {
        if (zoneOfStop.get(i) != lastZone) {
            lastZone = zoneOfStop.get(i);
            out << "  Zone " << (lastZone + 1) << ":";
        }
        out << "  " << map.nameOf(route.order.get(i));
        if (i + 1 == route.order.size() || zoneOfStop.get(i + 1) != lastZone) {
            out << "\n";
        } else {
            out << ",";
        }
    }
    out << "  Day-plan total: " << route.totalKm << " km, Rs ";
    out.precision(0);
    out << route.cost << "\n";
    out.precision(1);
}

// Every zone with its places (zones found with recursive DFS; iterative DFS checked against it).
void printZones(std::ostream& out, const CityMap& map, const NearbyGraph& graph) {
    fixedFormat(out);
    int n = map.placeCount();
    int* zoneOf = new int[n];
    int* zoneOf2 = new int[n];
    int zones = graph.findZonesRecursive(zoneOf);
    int zones2 = graph.findZonesIterative(zoneOf2);
    bool same = zones == zones2;
    for (int i = 0; i < n; i++) {
        if (zoneOf[i] != zoneOf2[i]) same = false;
    }
    out << "Nearby graph with R = " << graph.radius() << " km: " << graph.edgeCount() << " links, "
        << zones << " zones (recursive DFS and iterative DFS " << (same ? "agree" : "DISAGREE") << ")\n";
    for (int z = 0; z < zones; z++) {
        out << "  Zone " << (z + 1) << ": ";
        bool first = true;
        for (int i = 0; i < n; i++) {
            if (zoneOf[i] == z) {
                out << (first ? "" : ", ") << map.nameOf(i);
                first = false;
            }
        }
        out << "\n";
    }
    delete[] zoneOf;
    delete[] zoneOf2;
}

// Shortest drive a -> b and b -> a side by side, to show the one-way effect.
void printBothDirections(std::ostream& out, const CityMap& map, int a, int b) {
    fixedFormat(out);
    ShortestPaths sp(map);
    DynArray<int> path;
    int from[2] = {a, b};
    int to[2] = {b, a};
    for (int i = 0; i < 2; i++) {
        sp.run(from[i]);
        sp.pathTo(to[i], path);
        out << map.nameOf(from[i]) << " -> " << map.nameOf(to[i]) << ": " << sp.distanceTo(to[i])
            << " km (direct table value " << map.distance(from[i], to[i]) << " km)\n    route: ";
        printPath(out, map, path);
        out << "\n";
    }
    sp.run(a);
    double ab = sp.distanceTo(b);
    sp.run(b);
    double ba = sp.distanceTo(a);
    double diff = ab > ba ? ab - ba : ba - ab;
    out << "Difference between the two directions: " << diff << " km (one-way streets)\n";
}

// Sort the distance list with merge sort, then use binary and linear search for "within X km".
void printPlacesWithin(std::ostream& out, const CityMap& map, int start, double maxKm) {
    fixedFormat(out);
    DynArray<SortRecord> list;
    buildDistanceList(map, start, list);
    mergeSort(list, SORT_BY_KEY);
    int linearCmp = 0;
    int binaryCmp = 0;
    int linearIndex = linearSearchFirstGreater(list, maxKm, linearCmp);
    int binaryIndex = binarySearchFirstGreater(list, maxKm, binaryCmp);
    out << "Places by shortest driving distance from " << map.nameOf(start) << " (merge sort):\n";
    for (int i = 0; i < list.size(); i++) {
        out << (i < binaryIndex ? "  * " : "    ");
        padRight(out, map.nameOf(list.get(i).id), 24);
        number(out, list.get(i).key, 6, 1);
        out << " km  " << categoryName(list.get(i).group) << "\n";
    }
    out << binaryIndex << " places within " << maxKm << " km (marked *).";
    if (binaryIndex < list.size()) {
        out << " First place farther than " << maxKm << " km: " << map.nameOf(list.get(binaryIndex).id) << ".";
    }
    out << "\nBinary search: " << binaryCmp << " comparisons, linear search: " << linearCmp
        << " comparisons (" << (linearIndex == binaryIndex ? "same answer" : "DIFFERENT ANSWER") << ")\n";
}

// The k closest places, taken from a min-heap.
void printKNearest(std::ostream& out, const CityMap& map, int start, int k) {
    fixedFormat(out);
    DynArray<SortRecord> nearest;
    kNearest(map, start, k, nearest);
    out << k << " nearest places to " << map.nameOf(start) << " (min-heap, popped " << k << " times):\n";
    for (int i = 0; i < nearest.size(); i++) {
        out << "  " << (i + 1) << ". ";
        padRight(out, map.nameOf(nearest.get(i).id), 24);
        number(out, nearest.get(i).key, 6, 1);
        out << " km\n";
    }
}

// All places with their id and category.
void printPlaceList(std::ostream& out, const CityMap& map) {
    for (int i = 0; i < map.placeCount(); i++) {
        out << "  ";
        out.width(2);
        out << i << "  ";
        padRight(out, map.nameOf(i), 24);
        out << categoryName(map.place(i).category) << "\n";
    }
}

// In-order walk of the AVL tree = alphabetical list.
void printAlphabetical(std::ostream& out, const CityMap& map, const AVLTree& tree) {
    DynArray<int> ids;
    tree.inOrder(ids);
    out << "Alphabetical (AVL in-order walk; height " << tree.height() << ", " << tree.size()
        << " names, " << tree.rotationCount() << " rotations, balanced: " << (tree.isBalanced() ? "yes" : "NO") << "):\n";
    for (int i = 0; i < ids.size(); i++) {
        out << "  " << map.nameOf(ids.get(i)) << "\n";
    }
}

// Facts about the data that the viva may ask about.
void printMapSummary(std::ostream& out, const CityMap& map) {
    fixedFormat(out);
    double averagePercent = 0.0;
    int over50 = 0;
    map.asymmetryStats(averagePercent, over50);
    out << map.placeCount() << " places, " << map.directedEdgeCount() << " directed distances.\n";
    out << "Directions differ on average by " << averagePercent << "%; " << over50
        << " pairs differ by more than 50%.\n";
    out << countShortcutPairs(map) << " of " << map.directedEdgeCount()
        << " ordered pairs have a shorter route through another place than the direct value.\n";
}

// Plan with all methods, then print the best route, the comparison and the zone day plan.
void printFullPlan(std::ostream& out, const CityMap& map, RoutePlanner& planner, const NearbyGraph& zones) {
    RouteResult exact = planner.solveExact();
    RouteResult nearest = planner.solveNearestNeighbour();
    RouteResult typed = planner.typedOrder();
    DynArray<ComparisonRow> rows;
    compareRoutes(exact, nearest, typed, planner.request().fuel, rows);
    printRoute(out, map, exact);
    out << "\n";
    printComparison(out, rows);
    out << "\n";
    DynArray<int> zoneOfStop;
    RouteResult byZone = planner.zonePlan(zones, zoneOfStop);
    printZonePlan(out, map, byZone, zoneOfStop);
    out << "\nOther orders in detail:\n";
    printRoute(out, map, nearest);
    printRoute(out, map, typed);
}
