// RoutePlanner.cpp - stop table, exact backtracking, nearest neighbour, zone plan.
#include "RoutePlanner.h"
#include "Dijkstra.h"
#include "Queue.h"
#include "Sorting.h"

// Empty request: no start yet, round trip, default fuel numbers.
TripRequest::TripRequest() {
    start = -1;
    end = -1;
    roundTrip = true;
}

// Empty result.
RouteResult::RouteResult() {
    valid = false;
    method = "";
    totalKm = 0.0;
    litres = 0.0;
    cost = 0.0;
    minutes = 0.0;
    recursiveCalls = 0;
    completeTours = 0;
    prunedBranches = 0;
}

// True if id is a real place number.
static bool validPlace(const CityMap& map, int id) {
    return id >= 0 && id < map.placeCount();
}

// Check stops: known, not repeated, not equal to start/end, at most MAX_EXACT_STOPS.
static bool validateStops(const CityMap& map, const TripRequest& r, std::ostream& errors) {
    bool ok = true;
    if (r.stops.size() == 0) {
        errors << "Choose at least one place to visit.\n";
        ok = false;
    }
    if (r.stops.size() > MAX_EXACT_STOPS) {
        errors << "Too many stops (" << r.stops.size() << "). The exact search allows at most "
               << MAX_EXACT_STOPS << " stops (8! = 40,320 orders).\n";
        ok = false;
    }
    for (int i = 0; i < r.stops.size(); i++) {
        int s = r.stops.get(i);
        if (!validPlace(map, s)) {
            errors << "Stop " << (i + 1) << " is not a known place.\n";
            ok = false;
            continue;
        }
        if (r.stops.indexOf(s) != i) {
            errors << "'" << map.nameOf(s) << "' is listed twice.\n";
            ok = false;
        }
        if (s == r.start || (!r.roundTrip && s == r.end)) {
            errors << "'" << map.nameOf(s) << "' is already the start/end place; remove it from the stops.\n";
            ok = false;
        }
    }
    return ok;
}

// Check start, end, fuel numbers and stops. Prints every problem found.
bool validateTrip(const CityMap& map, const TripRequest& r, std::ostream& errors) {
    bool ok = true;
    if (!validPlace(map, r.start)) {
        errors << "Choose a valid start place.\n";
        ok = false;
    }
    if (!r.roundTrip && !validPlace(map, r.end)) {
        errors << "Choose a valid end place for a one-way trip.\n";
        ok = false;
    }
    if (!r.roundTrip && r.start == r.end && validPlace(map, r.start)) {
        errors << "For a one-way trip the end place must be different from the start (use round trip instead).\n";
        ok = false;
    }
    if (r.fuel.kmPerLitre <= 0.0) { errors << "Fuel economy (km per litre) must be more than 0.\n"; ok = false; }
    if (r.fuel.pricePerLitre <= 0.0) { errors << "Petrol price must be more than 0.\n"; ok = false; }
    if (r.fuel.averageSpeedKmh <= 0.0) { errors << "Average speed must be more than 0.\n"; ok = false; }
    if (!validateStops(map, r, errors)) {
        ok = false;
    }
    return ok;
}

// Nothing allocated yet.
RoutePlanner::RoutePlanner(const CityMap& cityMap) : map(cityMap) {
    stopCount = 0;
    points = 0;
    pointPlace = 0;
    table = 0;
    used = 0;
    current = 0;
    best = 0;
    bestKm = 0.0;
    calls = 0;
    tours = 0;
    pruned = 0;
}

// Free all arrays.
RoutePlanner::~RoutePlanner() {
    freeTable();
}

// Delete the table rows, the row array and the backtracking arrays.
void RoutePlanner::freeTable() {
    if (table != 0) {
        for (int i = 0; i < points; i++) {
            delete[] table[i];
        }
        delete[] table;
    }
    delete[] pointPlace;
    delete[] used;
    delete[] current;
    delete[] best;
    table = 0;
    pointPlace = 0;
    used = 0;
    current = 0;
    best = 0;
    points = 0;
}

// Validate, then allocate the point list and fill the table with Dijkstra.
bool RoutePlanner::prepare(const TripRequest& request, std::ostream& errors) {
    freeTable();
    if (!validateTrip(map, request, errors)) {
        return false;
    }
    req = request;
    stopCount = req.stops.size();
    points = stopCount + (req.roundTrip ? 1 : 2);
    pointPlace = new int[points];
    pointPlace[0] = req.start;
    for (int i = 0; i < stopCount; i++) {
        pointPlace[i + 1] = req.stops.get(i);
    }
    if (!req.roundTrip) {
        pointPlace[stopCount + 1] = req.end;
    }
    used = new bool[points];
    current = new int[points];
    best = new int[points];
    buildTable();
    return true;
}

// One Dijkstra run per point gives a whole row of the table.
void RoutePlanner::buildTable() {
    table = new double*[points];
    ShortestPaths sp(map);
    for (int a = 0; a < points; a++) {
        table[a] = new double[points];
        sp.run(pointPlace[a]);
        for (int b = 0; b < points; b++) {
            table[a][b] = sp.distanceTo(pointPlace[b]);
        }
    }
}

// The request that was prepared.
const TripRequest& RoutePlanner::request() const {
    return req;
}

// Number of rows/columns in the stop table.
int RoutePlanner::pointCount() const {
    return points;
}

// Place id of a table row/column.
int RoutePlanner::placeOfPoint(int point) const {
    return pointPlace[point];
}

// Shortest km between two points.
double RoutePlanner::tableKm(int fromPoint, int toPoint) const {
    return table[fromPoint][toPoint];
}

// Where a tour ends: back at point 0 (round trip) or at the last point (one-way).
int RoutePlanner::finishPoint() const {
    return req.roundTrip ? 0 : stopCount + 1;
}

// Print the stop-to-stop table (row = from, column = to).
void RoutePlanner::printStopTable(std::ostream& out) const {
    out.setf(std::ios::fixed);
    out.precision(1);
    out << "Stop-to-stop table (Dijkstra km, row = from, column = to):\n     ";
    for (int b = 0; b < points; b++) {
        out << "   P" << b;
    }
    out << "\n";
    for (int a = 0; a < points; a++) {
        out << "  P" << a << " ";
        for (int b = 0; b < points; b++) {
            out.width(5);
            out << table[a][b];
        }
        out << "  " << map.nameOf(pointPlace[a]) << "\n";
    }
}

// Print `depth` levels of indentation for the recursion tree.
static void indent(std::ostream& out, int depth) {
    for (int i = 0; i <= depth; i++) {
        out << "   ";
    }
}

// All stops are placed: add the drive to the finish and keep it if it beats the best.
void RoutePlanner::finishTour(int lastPoint, double kmSoFar, std::ostream* trace) {
    tours++;
    double total = kmSoFar + table[lastPoint][finishPoint()];
    bool better = total < bestKm - EPS;
    if (better) {
        bestKm = total;
        for (int d = 0; d < stopCount; d++) {
            best[d] = current[d];
        }
    }
    if (trace) {
        indent(*trace, stopCount);
        *trace << "-> " << map.nameOf(pointPlace[finishPoint()]) << " : complete tour " << total << " km"
               << (better ? "  NEW BEST" : "") << "\n";
    }
}

// Place stop point p at position `depth`, unless the partial route is already too long.
void RoutePlanner::tryNextStop(int depth, int lastPoint, double kmSoFar, int p, std::ostream* trace) {
    double newKm = kmSoFar + table[lastPoint][p];
    if (newKm >= bestKm - EPS) {          // cannot beat the best: prune this whole branch
        pruned++;
        if (trace) {
            indent(*trace, depth);
            *trace << "-> " << map.nameOf(pointPlace[p]) << " (" << newKm << " km) PRUNED, best is " << bestKm << "\n";
        }
        return;
    }
    if (trace) {
        indent(*trace, depth);
        *trace << "-> " << map.nameOf(pointPlace[p]) << " (" << newKm << " km)\n";
    }
    used[p] = true;                       // choose
    current[depth] = p;
    backtrack(depth + 1, p, newKm, trace); // explore
    used[p] = false;                      // un-choose (backtrack)
}

// depth = how many stops are already placed. Try every unused stop as the next one.
void RoutePlanner::backtrack(int depth, int lastPoint, double kmSoFar, std::ostream* trace) {
    calls++;
    if (depth == stopCount) {
        finishTour(lastPoint, kmSoFar, trace);
        return;
    }
    for (int p = 1; p <= stopCount; p++) {
        if (!used[p]) {
            tryNextStop(depth, lastPoint, kmSoFar, p, trace);
        }
    }
}

// Exact best order: start the recursion at the start point with 0 km.
RouteResult RoutePlanner::solveExact(std::ostream* trace) {
    if (trace && stopCount > MAX_TRACE_STOPS) {
        *trace << "(Recursion tree is only printed for up to " << MAX_TRACE_STOPS << " stops.)\n";
        trace = 0;
    }
    for (int p = 0; p < points; p++) {
        used[p] = false;
    }
    bestKm = INFINITE_KM;
    calls = 0;
    tours = 0;
    pruned = 0;
    if (trace) {
        trace->setf(std::ios::fixed);
        trace->precision(1);
        *trace << "start " << map.nameOf(req.start) << " (0.0 km)\n";
    }
    backtrack(0, 0, 0.0, trace);
    DynArray<int> order;
    for (int d = 0; d < stopCount; d++) {
        order.add(pointPlace[best[d]]);
    }
    RouteResult result = evaluate(order, "Exact best (backtracking)");
    result.recursiveCalls = calls;
    result.completeTours = tours;
    result.prunedBranches = pruned;
    return result;
}

// Greedy: from fromPoint, repeatedly move to the closest remaining candidate point.
// Ties go to the candidate that comes first in the list.
void RoutePlanner::nearestOrder(int fromPoint, DynArray<int>& candidates, DynArray<int>& orderOut) const {
    int here = fromPoint;
    while (!candidates.isEmpty()) {
        int bestIndex = 0;
        for (int i = 1; i < candidates.size(); i++) {
            if (table[here][candidates.get(i)] < table[here][candidates.get(bestIndex)] - EPS) {
                bestIndex = i;
            }
        }
        here = candidates.get(bestIndex);
        orderOut.add(here);
        candidates.removeAt(bestIndex);
    }
}

// Nearest-neighbour heuristic over all stops, starting at the start point.
RouteResult RoutePlanner::solveNearestNeighbour() {
    DynArray<int> candidates;
    for (int p = 1; p <= stopCount; p++) {
        candidates.add(p);
    }
    DynArray<int> pointOrder;
    nearestOrder(0, candidates, pointOrder);
    DynArray<int> order;
    for (int i = 0; i < pointOrder.size(); i++) {
        order.add(pointPlace[pointOrder.get(i)]);
    }
    return evaluate(order, "Nearest neighbour (greedy)");
}

// The order the user typed: put the stops in a queue and take them out in turn.
RouteResult RoutePlanner::typedOrder() {
    Queue<int> toVisit;
    for (int i = 0; i < stopCount; i++) {
        toVisit.enqueue(req.stops.get(i));
    }
    DynArray<int> order;
    while (!toVisit.isEmpty()) {
        order.add(toVisit.dequeue());
    }
    return evaluate(order, "Order as typed");
}

// Day plan: go to the zone of the nearest remaining stop, visit all of that zone's
// stops (nearest-neighbour inside the zone), then move on to the next zone.
RouteResult RoutePlanner::zonePlan(const NearbyGraph& zones, DynArray<int>& zoneOfStop) {
    int* zoneOf = new int[map.placeCount()];
    zones.findZonesRecursive(zoneOf);
    DynArray<int> remaining;
    for (int p = 1; p <= stopCount; p++) {
        remaining.add(p);
    }
    DynArray<int> pointOrder;
    int here = 0;
    while (!remaining.isEmpty()) {
        DynArray<int> first;
        nearestOrder(here, remaining, first);          // empties `remaining`; we only use the first item
        int zone = zoneOf[pointPlace[first.get(0)]];
        DynArray<int> sameZone;
        for (int i = 0; i < first.size(); i++) {
            int p = first.get(i);
            if (zoneOf[pointPlace[p]] == zone) sameZone.add(p);
            else remaining.add(p);                     // other zones wait for later
        }
        nearestOrder(here, sameZone, pointOrder);
        here = pointOrder.get(pointOrder.size() - 1);
    }
    DynArray<int> order;
    zoneOfStop.clear();
    for (int i = 0; i < pointOrder.size(); i++) {
        order.add(pointPlace[pointOrder.get(i)]);
        zoneOfStop.add(zoneOf[pointPlace[pointOrder.get(i)]]);
    }
    delete[] zoneOf;
    return evaluate(order, "Grouped by zone (day plan)");
}

// Build the legs start -> stops... -> finish with Dijkstra paths, then the totals.
RouteResult RoutePlanner::evaluate(const DynArray<int>& stopOrder, const char* method) const {
    RouteResult result;
    result.method = method;
    result.order = stopOrder;
    DynArray<int> sequence;
    sequence.add(req.start);
    for (int i = 0; i < stopOrder.size(); i++) {
        sequence.add(stopOrder.get(i));
    }
    sequence.add(req.roundTrip ? req.start : req.end);
    ShortestPaths sp(map);
    for (int i = 0; i + 1 < sequence.size(); i++) {
        Leg leg;
        leg.from = sequence.get(i);
        leg.to = sequence.get(i + 1);
        sp.run(leg.from);
        leg.km = sp.distanceTo(leg.to);
        sp.pathTo(leg.to, leg.path);
        result.legs.addBack(leg);
        result.totalKm += leg.km;
    }
    result.litres = req.fuel.litres(result.totalKm);
    result.cost = req.fuel.cost(result.totalKm);
    result.minutes = req.fuel.minutes(result.totalKm);
    result.valid = true;
    return result;
}

// Fill one comparison row, measured against the exact best.
static ComparisonRow makeRow(const RouteResult& r, const RouteResult& exact, const FuelSettings& fuel) {
    ComparisonRow row;
    row.label = r.method;
    row.km = r.totalKm;
    row.litres = r.litres;
    row.cost = r.cost;
    row.minutes = r.minutes;
    row.extraKm = r.totalKm - exact.totalKm;
    row.extraCost = fuel.cost(row.extraKm);
    row.extraPercent = exact.totalKm > 0.0 ? 100.0 * row.extraKm / exact.totalKm : 0.0;
    return row;
}

// Three rows, then sort them by km with our insertion sort (SortRecord id = row index).
void compareRoutes(const RouteResult& exact, const RouteResult& nearest, const RouteResult& typed,
                   const FuelSettings& fuel, DynArray<ComparisonRow>& rows) {
    ComparisonRow unsorted[3];
    unsorted[0] = makeRow(exact, exact, fuel);
    unsorted[1] = makeRow(nearest, exact, fuel);
    unsorted[2] = makeRow(typed, exact, fuel);
    DynArray<SortRecord> keys;
    for (int i = 0; i < 3; i++) {
        SortRecord r;
        r.id = i;
        r.key = unsorted[i].km;
        r.group = 0;
        keys.add(r);
    }
    insertionSort(keys, SORT_BY_KEY);
    rows.clear();
    for (int i = 0; i < keys.size(); i++) {
        rows.add(unsorted[keys.get(i).id]);
    }
}
