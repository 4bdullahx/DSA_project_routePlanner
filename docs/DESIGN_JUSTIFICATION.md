# Design Justification

This document explains **what we used, why, and what we deliberately did not use**. Every data
structure in `core/` is written by us; `core/` uses no STL containers and no Qt.

## 1. The problem in one paragraph

A student group visiting Lahore picks up to 8 places, a start place and (for a one-way trip) an end
place. We must return the visiting order with the **least total driving distance** (distance is our
proxy for petrol), plus litres, cost and time. Lahore has one-way streets, so the distance table is
**directed**: A→B is often different from B→A (for example Delhi Gate → Food Street is 3.4 km but Food
Street → Delhi Gate is 6.6 km). Choosing the best order is therefore the **asymmetric travelling
salesman problem (ATSP)**.

## 2. Data structures used

| Structure | File | Where it is used | Why this structure |
|---|---|---|---|
| Dynamic array `DynArray<T>` | `core/DynArray.h` | place list, chosen stops, visiting orders, paths, sort input, heap storage | O(1) access by index; doubling gives O(1) amortised `add`. Replaces `std::vector`. |
| Singly linked list `LinkedList<T>` | `core/LinkedList.h` | adjacency lists of both graphs; the list of legs of a route | Each place has a variable number of neighbours; appending a node is O(1) with a tail pointer; walking the list is all the graph algorithms need. |
| Stack `Stack<T>` (linked) | `core/Stack.h` | rebuilding a path from `previous[]`; iterative DFS; "undo last stop" | Walking `previous[]` gives the path backwards (target → source); a stack reverses it. DFS is naturally LIFO. Undo = "take back the most recent action". |
| Queue `Queue<T>` (linked) | `core/Queue.h` | BFS; the "order as typed" list of stops still to visit | BFS must visit places in order of distance in hops, which is exactly FIFO. |
| Binary min-heap `MinHeap` | `core/MinHeap.h/.cpp` | Dijkstra (nearest unvisited place), Prim, "k nearest places" | `insert` and `extractMin` in O(log n) instead of scanning all places each time. |
| AVL tree `AVLTree` | `core/AVLTree.h/.cpp` | look up a typed place name; alphabetical listing (in-order walk) | O(log n) search that stays O(log n) even if names are inserted in sorted order (a plain BST would become a linked list). The tests insert the 20 names alphabetically and check the tree is still balanced (height 5). |
| Adjacency matrix (`double**`) | `core/CityMap.cpp` | direct distance lookups, the table printout | See section 3. |
| Adjacency list (array of `LinkedList<Edge>`) | `core/CityMap.cpp`, `core/NearbyGraph.cpp` | Dijkstra walks the driving graph's lists; DFS/BFS/Prim walk the nearby graph's lists | Required by the brief; natural for the sparse nearby graph. |

## 3. Adjacency matrix vs adjacency list for the driving graph

The driving graph is **complete**: every one of the 20 × 19 = 380 ordered pairs has a distance
(density 100 %). The program prints this comparison (console option 3, GUI "Graph" tab):

```
Adjacency matrix: 3360 bytes  (20 x 20 doubles of 8 bytes + row pointers)
Adjacency list:   9600 bytes  (380 nodes of 24 bytes + 20 list headers)
```

* A list node stores the destination (4 bytes), the weight (8 bytes), padding and a `next` pointer
  (8 bytes) = 24 bytes per edge, while the matrix stores only the 8-byte weight.
* The matrix answers "distance from A to B" in O(1); the list needs O(degree) = O(19).
* A list only saves memory when the graph is **sparse** (E much smaller than V²). Ours is dense, so the
  matrix is the natural choice. We still build the list because the brief requires both forms and
  because Dijkstra, written in the textbook "for each neighbour" style, reads naturally from a list.
* The **nearby graph** is sparse (12 links at R = 2 km), so there a list is clearly the right choice.

## 4. Algorithms used

| Algorithm | File / function | Complexity (V = 20 places, k ≤ 8 stops) | Why |
|---|---|---|---|
| Dijkstra with binary heap, lazy deletion | `Dijkstra.cpp` `ShortestPaths::run` | O(E log E) per run | All weights are positive. In **62 of 380** ordered pairs a route through another place is shorter than the direct value (OSRM gives the fastest route, not the shortest), so we can never trust the direct value. |
| Path rebuild with a stack | `ShortestPaths::pathTo` | O(V) | Turns `previous[]` into start → end order. |
| Stop-to-stop table | `RoutePlanner::buildTable` | (k + 2) Dijkstra runs | The route search only needs shortest distances between the chosen points. |
| Exact order: recursion + backtracking + pruning | `RoutePlanner::backtrack`, `tryNextStop`, `finishTour` | O(k!) worst case; 8! = 40,320 | The only way to guarantee the best ATSP order with simple code. Pruning stops a partial route as soon as it is already ≥ the best complete tour. Test 7 (8 stops): 45,148 recursive calls, 2,536 complete tours, about 1.5 ms. |
| Nearest-neighbour heuristic | `RoutePlanner::nearestOrder` | O(k²) | Fast greedy answer for comparison; on test 7 it is 69.6 km vs 67.5 km exact (3.1 % worse). |
| Zone day plan | `RoutePlanner::zonePlan` | O(k²) | Greedy over zones: finish a zone before moving on. Practical for a sightseeing day, not optimal. |
| DFS recursive and iterative | `NearbyGraph::findZonesRecursive`, `findZonesIterative`, `dfsOrder...` | O(V + E) | Connected components = zones. Two versions show that recursion uses the call stack and the iterative one uses our `Stack`. |
| BFS | `NearbyGraph::bfsHops` | O(V + E) | Fewest "nearby hops" between two places (unweighted shortest path). |
| Prim (P2) | `NearbyGraph::primMST` | O(E log E) | Extra analysis on the **undirected** nearby graph with symmetrised weights (average of both directions). Gives a spanning *forest* (one tree per zone). |
| Bubble, insertion, merge sort | `Sorting.cpp` | O(n²), O(n²) (O(n) if nearly sorted), O(n log n) | Ranking places by distance or category and sorting the comparison table; benchmark shows the growth rates. All three are stable, so they give identical output. |
| Linear vs binary search | `Searching.cpp` | O(n) vs O(log n) | "First place farther than X km" / "places within X km" on the sorted distance list. |

## 5. Deliberately NOT used (and why)

| Not used | Reason |
|---|---|
| **STL containers** (`vector`, `map`, `set`, `queue`, `stack`, `priority_queue`, `list`, `std::sort`) | Rule of the project: every structure must be ours so every member can explain and trace it. `std::string` is used only for place names (and keys built from them). |
| **B-tree / B+ tree** | Designed for data on disk (large blocks, few disk reads). We have 20 names in memory; an AVL tree is simpler and already O(log n). |
| **Hash table** | Would give O(1) name lookup, but the AVL tree also gives the alphabetical listing for free, and is in the syllabus module we must cover. With 20 names the difference is negligible. |
| **Bellman-Ford** | Needed only for negative edge weights. Distances are always positive, so Dijkstra is correct and faster (O(E log V) vs O(V·E)). |
| **Floyd-Warshall** | Would give all-pairs shortest paths in O(V³) = 8,000 steps, which is fine for 20 places, but we only need the rows for the k + 2 chosen points, and Dijkstra + heap is the topic we must demonstrate. |
| **Kruskal** | Prim already demonstrates MST; Kruskal would also need a union-find structure. MST is only an extra analysis (P2). |
| **MST on the driving graph** | An MST is defined for **undirected** graphs. The driving graph is directed (the directed version is an "arborescence", Edmonds' algorithm, outside the syllabus). That is why Prim runs only on the undirected nearby graph. |
| **Dynamic programming (Held-Karp) for TSP** | O(2^k · k²) is faster than k! for large k, but needs a 2^k × k table and bitmasks; harder to trace on paper. With k ≤ 8, backtracking with pruning finishes in milliseconds. |
| **A\*** | Needs a good admissible heuristic (straight-line distance). Our coordinates are approximate and only for drawing, and the graph is tiny, so Dijkstra is enough. |
| **Fibonacci heap / decrease-key** | We use "lazy deletion" (push a new entry, skip stale ones), which keeps the heap simple and is still O(E log E). |
| **Quick sort** | The brief allows merge sort *or* quick sort; merge sort is stable and always O(n log n), so all three of our sorts give identical output (checked by the tests). |
| **Live traffic / time-dependent weights** | Out of scope. Constant consumption and constant average speed are assumed on every road. |

## 6. Honest limitations

* Distances come from OSRM's **fastest** route and can differ from Google Maps; no live traffic.
* Coordinates are approximate and used only for drawing; OSRM snapped each point to the nearest road
  (up to about 570 m for the airport).
* Only 20 hand-picked places; there is no junction-level road network, so "passes through" means
  "passes through another of our 20 places", not real streets.
* Exact search is limited to 8 stops (8! = 40,320 orders). More stops are rejected with a message.
* The zone day plan is a greedy heuristic, not optimal.
