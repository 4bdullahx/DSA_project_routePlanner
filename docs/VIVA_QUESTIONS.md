# Viva Questions and "Modify This Live" Tasks

Short answers. Every member should be able to answer **all** of them and point to the code.

## A. Project and data

1. **What does the program do?** Given a start place, optional end place and up to 8 places in Lahore, it finds the visiting order with the shortest total driving distance (least petrol) and reports km, litres, cost and time.
2. **Why is distance a proxy for petrol?** We assume constant consumption (km per litre), so litres = km / km_per_litre; shortest km = fewest litres = lowest cost.
3. **Where does the data come from?** OpenStreetMap road data (© OSM contributors, ODbL), with distances computed by the OSRM routing engine (car profile). It is in `data/lahore_map.txt`.
4. **Why is the graph directed?** One-way streets: A→B can be a different length from B→A (Delhi Gate → Food Street 3.4 km, Food Street → Delhi Gate 6.6 km).
5. **How different are the two directions?** About 12 % on average (difference ÷ longer direction); 6 pairs differ by more than 50 %. `CityMap::asymmetryStats`.
6. **Why not just use the direct table value?** OSRM returns the fastest route, not the shortest. In 62 of 380 ordered pairs a route through another place is shorter (MM Alam Road → Badshahi Mosque: 14.6 km direct, 12.2 km via Fortress Stadium). So we run Dijkstra.
7. **What are the coordinates used for?** Only for drawing the GUI map. No algorithm uses them.
8. **What does the loader check?** Comments/blank lines skipped; exactly 20 PLACE and 20 DIST lines; 20 numbers per DIST; known names and categories; diagonal 0; others positive; errors give the line number (`CityMap::loadFromFile`, `readPlaceLine`, `readDistLine`, `checkTable`).

## B. Linear structures

9. **How does `DynArray` grow?** When full, `grow()` allocates twice the capacity, copies, deletes the old block. Amortised O(1) per `add`.
10. **Why doubling and not +1?** +1 would copy on every add: O(n²) total. Doubling copies fewer than 2n items in total.
11. **Why do `DynArray` and `LinkedList` have copy constructors?** `RouteResult` and `Leg` are returned by value; without a deep copy two objects would share one block and both would `delete` it (double free).
12. **Why does `LinkedList` keep a tail pointer?** So `addBack` is O(1) instead of walking the whole list.
13. **Where is the stack used?** `ShortestPaths::pathTo` (reverse the prev[] chain), `findZonesIterative`/`dfsOrderIterative`, `StopSelection::undoLast`.
14. **Why does the path rebuild need a stack?** Following `prev[]` gives target → … → source; a stack reverses it to source → target.
15. **Where is the queue used?** BFS (`bfsHops`) and `typedOrder` (stops still to visit, in typed order).
16. **How does undo work if the user unticks a place by hand?** `remove` only deletes from the array; `undoLast` pops the history and skips places that are no longer chosen.

## C. Heap and AVL tree

17. **Heap index formulas?** parent (i−1)/2, children 2i+1 and 2i+2.
18. **Cost of insert / extractMin?** O(log n): at most one swap per level.
19. **What is lazy deletion in our Dijkstra?** Instead of decreasing a key we push a new entry; when an old (stale) entry is popped for a place that is already final, we skip it.
20. **How do we get the k nearest places?** Insert every place with its Dijkstra distance into the heap and pop k times (`kNearest`).
21. **What is the AVL rule?** For every node |height(left) − height(right)| ≤ 1.
22. **Name the four rotation cases.** LL (rotate right), RR (rotate left), LR (rotate child left, then node right), RL (rotate child right, then node left). `AVLTree::rebalance`.
23. **Why AVL instead of a plain BST?** Inserting names in alphabetical order makes a plain BST a linked list (height 20); AVL keeps height 5 (tested).
24. **How do you get the alphabetical list?** In-order traversal: left, node, right.

## D. Graphs

25. **Why an adjacency matrix for the driving graph?** It is complete (380 of 380 edges). Matrix: 3,360 bytes, O(1) lookup. List: 9,600 bytes (24-byte nodes). Lists only win for sparse graphs.
26. **Then why build the list at all?** The brief requires both; Dijkstra walks neighbours naturally from the list; and the nearby graph (12 links) really is sparse.
27. **Explain Dijkstra in three lines.** dist = ∞, dist[source] = 0; repeatedly take the closest non-final place from the heap and make it final; relax its outgoing edges.
28. **Why does Dijkstra work here and when would it fail?** All weights are positive. With negative edges a final place could later get a shorter path – then you need Bellman-Ford.
29. **Complexity of our Dijkstra?** O(E log E) with a binary heap and lazy deletion (E = 380).
30. **What is `EPS` for?** Sums of doubles like 0.1 + 3.2 might not equal 3.3 exactly. We only treat a new distance as better if it is smaller by more than 1e-9.
31. **How is the nearby graph built?** Undirected; a and b are linked if min(dist(a,b), dist(b,a)) ≤ R. At R = 2 km: 12 links, 10 zones.
32. **What is a zone?** A connected component of the nearby graph, found with DFS.
33. **Recursive vs iterative DFS?** Same result; recursion uses the call stack, the iterative version uses our `Stack`. We push neighbours in reverse so the visiting order matches.
34. **What does BFS give that DFS does not?** The fewest hops (shortest path in an unweighted graph), because it explores level by level.
35. **Why is Prim only on the nearby graph?** MST is defined for undirected graphs. The driving graph is directed. We symmetrise weights (average) for the nearby graph and get a spanning forest (one tree per zone).
36. **Why no Kruskal / Bellman-Ford?** Prim already shows MST (Kruskal would need union-find); Bellman-Ford is for negative weights, which we never have.

## E. Route search, sorting, searching

37. **What is the stop-to-stop table?** Dijkstra distances between the chosen points (start, stops, end): one Dijkstra run per point.
38. **Explain the backtracking.** `backtrack(depth, last, km)`: if every stop is placed, finish the tour; else for each unused stop: choose it, recurse, un-choose it.
39. **What is pruning?** If the partial route is already ≥ the best complete tour, the branch cannot win, so we stop (`tryNextStop`). For 8 stops: 45,148 calls and 2,536 complete tours instead of 40,320.
40. **Why try both A→B→C and C→B→A?** Distances are asymmetric, so they are different tours with different lengths.
41. **Why at most 8 stops?** 8! = 40,320 orders (milliseconds); 10! = 3.6 million and 12! = 479 million grow too fast.
42. **What does nearest neighbour do and how good is it?** Always drive to the closest unvisited stop. O(k²). Test 5: 43.2 vs 42.0 km; test 7: 69.6 vs 67.5 km (3.1 % worse).
43. **What is the zone day plan?** Go to the zone of the nearest remaining stop, visit all its stops, then move to the next zone. Practical, not optimal.
44. **Which sorts are stable and why does it matter?** All three (bubble, insertion, merge as written). Stable + tie-break by id → identical output (tested).
45. **Complexities of the sorts?** Bubble O(n²), insertion O(n²) but O(n) when nearly sorted, merge O(n log n) with O(n) extra memory. Benchmark at 5,000 values: about 217 ms / 58 ms / 2 ms.
46. **Why is binary search allowed on the distance list?** It is sorted by km first (merge sort). Binary search halves the range each step: O(log n).
47. **What does "first place farther than X km" tell us?** Its index = how many places are within X km.

## F. Code organisation

48. **Why is there no Qt in core/?** So the logic can be compiled with plain g++, tested from the console, and explained without GUI code. GUI and console call the same functions.
49. **How do the GUI and console show the same text?** `Report.cpp` writes to `std::ostream&`; the console passes `std::cout`, the GUI a `std::ostringstream`.
50. **How is `lahoreplanner` the default run target in Qt Creator?** It is the only target in the `qtc_runnable` folder (`FOLDER` property in CMakeLists.txt), so Qt Creator auto-creates a run configuration only for it.

---

## "Modify this live" tasks (where and how)

1. **Change the zone radius rule** (e.g. link only if *both* directions are ≤ R).
   `core/NearbyGraph.cpp`, `NearbyGraph::build`: replace
   `double shorter = ab < ba ? ab : ba;` with `double longer = ab > ba ? ab : ba;` and test
   `longer <= R + EPS_RADIUS`. Zones become smaller. (Test 8 will then fail, as expected.)
2. **Change the default radius.** `DEFAULT_RADIUS_KM` in `core/NearbyGraph.h`.
3. **Add a new category** (e.g. `park`). `core/Place.h`: add `CAT_PARK` before `CATEGORY_COUNT`;
   `core/Place.cpp`: add `"park"` to `CATEGORY_NAMES` in the same position; `gui/MapWidget.cpp`: add a
   colour to `categoryColour`. A place can then use `park` in a PLACE line (do not edit the submitted
   data file; use a copy for the demo).
4. **Make distances symmetric.** In `CityMap::loadFromFile`, after `checkTable` and before
   `buildAdjacencyList`, loop over pairs a < b and set both `matrix[a][b]` and `matrix[b][a]` to the
   smaller (or the average). Then A→B→C and C→B→A have the same length.
5. **Add a new place** (in a copy of the data file). Add a PLACE line, add a 21st number to every DIST
   line, add a new DIST line with 21 numbers, and change `EXPECTED_PLACES` to 21 in `core/CityMap.h`.
6. **Weight by time instead of distance.** With one average speed, time = km / speed is the same order
   (same answer). For per-road speeds: load a second matrix of minutes and give `Edge` a `minutes` field;
   in `ShortestPaths::relaxEdges` use `node->data.minutes` instead of `node->data.km`.
7. **Allow 9 stops.** `MAX_EXACT_STOPS` in `core/RoutePlanner.h` (9! = 362,880, still fast).
8. **Turn off pruning** to show its effect. In `RoutePlanner::tryNextStop` comment out the
   `if (newKm >= bestKm - EPS) {...}` block; the search counters in the output grow (8 stops: every one
   of the 40,320 orders becomes a complete tour).
9. **Change the default petrol price / fuel economy / speed.** `FuelSettings::FuelSettings()` in
   `core/FuelModel.cpp`.
10. **Make nearest neighbour prefer the later stop on ties.** In `RoutePlanner::nearestOrder` change
    the test to `table[here][candidates.get(i)] <= table[here][candidates.get(bestIndex)] + EPS`.
11. **Use the matrix inside Dijkstra instead of the list.** In `relaxEdges`, loop `for (int v = 0; v < n; v++)`
    with `if (v != u)` and use `map.distance(u, v)`. Same answers.
12. **Use a min-heap to sort** (heap sort) for "places within X km": insert all records, extract them in
    order into a new `DynArray`; compare with merge sort in the benchmark.
13. **Print the DFS order with recursion in trace mode.** Add an `std::ostream*` parameter to
    `dfsCollect` and print the place and depth on entry.
14. **Count Dijkstra relaxations.** Add an `int relaxations` member in `ShortestPaths`, increment in
    `relaxEdges`, print it after `run`.
15. **Change how the comparison table is sorted** (by cost instead of km). In `compareRoutes` set
    `r.key = unsorted[i].cost`.
