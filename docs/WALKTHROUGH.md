# Code Walkthrough

A file-by-file, function-by-function tour in simple language. Read it with the code open.
Suggested reading order: section 1 (the big picture), then `DynArray` → `LinkedList` → `Stack` →
`Queue` → `MinHeap` → `CityMap` → `Dijkstra` → `RoutePlanner` → the rest.

---

## 1. The big picture: what happens when you press "Plan route"

1. **Load** (`CityMap::loadFromFile`): read `data/lahore_map.txt`, check it, fill the 20 × 20
   **adjacency matrix**, then build the **adjacency list** from it.
2. **Collect input** (GUI `MainWindow::buildTripRequest` or console `ConsoleMenu::readTrip`): start,
   end (one-way only), stops in the order the user chose them, fuel numbers → a `TripRequest`.
3. **Validate and build the stop table** (`RoutePlanner::prepare`): `validateTrip` checks the input;
   then one **Dijkstra** run from the start and from each stop fills a small table of shortest
   distances between the chosen points ("points": P0 = start, P1..Pk = stops, Pk+1 = end).
4. **Choose an order**:
   * `solveExact`: **recursion/backtracking** tries every order, **pruning** partial routes that are
     already too long;
   * `solveNearestNeighbour`: greedy;
   * `typedOrder`: the user's order (taken from a **queue**);
   * `zonePlan`: visit one **zone** (DFS component of the nearby graph) at a time.
5. **Evaluate** (`RoutePlanner::evaluate`): for each consecutive pair of points, run Dijkstra again,
   rebuild the actual path with a **stack** (`pathTo`) and store it as a `Leg` in a **linked list**.
   Add up km, then litres, cost and time with `FuelSettings`.
6. **Compare** (`compareRoutes`): three rows sorted by km with our **insertion sort**.
7. **Print** (`Report.cpp`): the same text for console and GUI. The GUI also draws the exact route.

---

## 2. core/ – data structures

### `DynArray.h` – dynamic array (our `vector`)
Fields: `items` (pointer to a block made with `new T[cap]`), `count` (items used), `cap` (slots).

| Function | What it does |
|---|---|
| `DynArray()` | Starts with capacity 4, count 0. |
| `~DynArray()` | `delete[] items`. |
| copy constructor / `operator=` | Deep copy through `copyFrom` (a new block, copy each item), so two arrays never share memory. Needed because `RouteResult` and `Leg` are returned by value. |
| `grow()` | Makes a block **twice** as big, copies the items, deletes the old block. |
| `add(value)` | If full, `grow()`; then `items[count++] = value`. Amortised O(1). |
| `get(i)` / `set(i, v)` | Direct index access, O(1). |
| `removeLast()` | `count--`. |
| `removeAt(i)` | Shift every later item one place left, O(n). |
| `indexOf(v)` / `contains(v)` | Linear search. |
| `size()`, `capacity()`, `isEmpty()`, `clear()` | `clear` only sets `count = 0` (memory is reused). |

### `LinkedList.h` – singly linked list
`ListNode<T> { data; next; }`. The list keeps `head`, `tail`, `count`.

| Function | What it does |
|---|---|
| `addFront(v)` | New node points to old head; becomes head. If the list was empty it is also the tail. |
| `addBack(v)` | New node is linked after `tail`, becomes the tail. O(1) thanks to the tail pointer. |
| `removeFront()` | Unlink and `delete` the head. |
| `front()`, `first()` | `first()` returns the head pointer so callers can walk: `for (node = list.first(); node != 0; node = node->next)`. |
| `clear()` / destructor | `removeFront()` until empty. |
| copy constructor / `operator=` | Copy node by node (`copyFrom`). |

### `Stack.h` – linked stack (LIFO)
`StackNode { data; below; }`, a `topPtr` and `count`. `push` puts a node on top, `pop` removes the top
node and returns its value, `top` peeks, `topNode` is used only for printing in trace mode. Copying is
disabled (`= delete`) because we never need it.

### `Queue.h` – linked queue (FIFO)
`QueueNode { data; next; }`, `frontPtr`, `backPtr`. `enqueue` links a node after the back,
`dequeue` unlinks the front. Both O(1).

### `MinHeap.h/.cpp` – binary min-heap
Stores `HeapItem { id, key }` in a `DynArray`. Index rules: parent `(i-1)/2`, children `2i+1`, `2i+2`.
Heap rule: a parent's key ≤ its children's keys, so the minimum is at index 0.

| Function | What it does |
|---|---|
| `insert(id, key)` | Add at the end (bottom of the tree), then `siftUp`. O(log n). |
| `siftUp(i)` | While the item is smaller than its parent, swap them. |
| `extractMin()` | Save item 0, move the last item to index 0, remove the last slot, `siftDown(0)`. O(log n). |
| `siftDown(i)` | Find the smaller child; if it is smaller than the item, swap and continue from there. |
| `peekMin`, `isEmpty`, `size`, `clear`, `itemAt` | Helpers. |
| `print(out)` | Prints the array, e.g. `[8:1.7, 9:2.8, 14:2.1]` (id:key) – used by Dijkstra trace. |

### `AVLTree.h/.cpp` – AVL tree keyed by place name
`AVLNode { key, placeId, height, left, right }`. Keys are normalised with `makeKey` ("Lahore_Fort",
"lahore fort" and "LAHORE FORT" all become `lahore fort`).

| Function | What it does |
|---|---|
| `insert(name, id)` → `insertAt` | Normal recursive BST insert; on the way back up every node calls `rebalance`. Duplicates are ignored. |
| `heightOf`, `balanceOf`, `updateHeight` | Height of an empty tree is 0; balance = height(left) − height(right). |
| `rotateRight(node)` | Left child becomes the root of this subtree; its right subtree moves to `node->left`. Heights updated bottom-up. |
| `rotateLeft(node)` | Mirror image. |
| `rebalance(node)` | Balance +2: if the left child leans right (LR case) rotate the child left first, then rotate right (LL). Balance −2: mirror (RL / RR). |
| `find(name)` | Iterative search: go left if smaller, right if bigger. Returns the place id or −1. |
| `inOrder(ids)` → `inOrderAt` | Left, node, right = alphabetical order. |
| `isBalanced`, `height`, `size`, `rotationCount` | Used by tests and the "alphabetical" printout. |
| `destroy`, `clear`, destructor | Post-order delete of all nodes. |

### `TextUtils.h/.cpp` – small text helpers (written by us)
* `splitWords(line, words, max)`: walks the line, writes `'\0'` after each word, stores pointers.
* `parseNumber(text, value)`: reads `[-]digits[.digits]` by hand; false if any other character.
* `underscoresToSpaces`: `Lahore_Fort` → `Lahore Fort`.
* `makeKey`: lower case, `_` and `-` become spaces, extra spaces removed.
* `sameName(a, b)`: compares keys.

### `Place.h/.cpp`
`Place { name, category, lat, lon }`; `enum Category { CAT_HERITAGE, …, CATEGORY_COUNT }`;
`categoryName(c)` and `categoryFromText(text)` (linear search in `CATEGORY_NAMES`).

---

## 3. core/ – the graphs

### `CityMap.h/.cpp` – the directed driving graph
Fields: `places` (`DynArray<Place>`), `matrix` (`double**`, `matrix[from][to]`), `adjList` (array of
`LinkedList<Edge>`, `Edge { to, km }`), `n`, `loaded`.

| Function | What it does |
|---|---|
| `findMapFile(first)` | Tries the given path, `data/…`, `../data/…`, `../../data/…`, then the source folder path set by CMake. |
| `loadFromFile(path, log)` | Reads line by line with `getline`, skips `#` and blank lines, dispatches `PLACE` / `DIST`, then `checkTable`, then `buildAdjacencyList`. Prints `20 places, 380 directed distances loaded`. On any error it prints the line number, frees memory and returns false. |
| `allocateMatrix(size)` | `new double*[n]`, then each row `new double[n]` filled with −1. |
| `readPlaceLine` | Needs exactly 4 values; rejects a 21st place, duplicate names, unknown categories, bad numbers. |
| `readDistLine` | Rejects DIST before all 20 PLACE lines, unknown place names, a second DIST for the same place, a count other than 20, bad numbers. Remembers the line number of each row. |
| `checkTable` | Every place has a DIST row; diagonal is 0; every other value is > 0 (errors give the row's line number). |
| `buildAdjacencyList` | For each `from`, for each `to ≠ from`: `adjList[from].addBack({to, km})`. 380 nodes. |
| `placeCount`, `place`, `nameOf`, `distance` | Accessors; `distance` is the **direct** value (not necessarily shortest). |
| `indexOf(name)` | Linear search with `sameName`. |
| `findPartial(text)` | Unique place whose name contains the text ("zoo" → Lahore Zoo; "mosque" is ambiguous → −1). |
| `neighbours(id)` | The adjacency list of one place. |
| `directedEdgeCount` | Sum of list sizes (380). |
| `matrixBytes`, `listBytes`, `printMemoryComparison` | 3,360 vs 9,600 bytes (see DESIGN_JUSTIFICATION). |
| `printMatrix`, `printAdjacencyList` | Show both representations. |
| `asymmetryStats` | Average of \|A→B − B→A\| ÷ the longer one (≈ 12 %), and how many pairs exceed 50 %. |
| `freeMemory`, destructor | `delete[]` each row, the row array and the list array. |

### `Dijkstra.h/.cpp` – shortest paths on the directed graph
`ShortestPaths` owns three arrays: `dist[]`, `prev[]`, `done[]`.

| Function | What it does |
|---|---|
| `run(source, trace)` | `dist = ∞` everywhere, `dist[source] = 0`, push source. Loop: pop the smallest; if it is already `done` it is a **stale** entry (we never decrease keys, we push again) → skip; else mark it done and `relaxEdges`. With `trace` it prints each pop, each relaxation, the heap array and the dist/prev table. |
| `relaxEdges(u, heap, trace)` | For each edge u→v in the adjacency list: if `dist[u] + km < dist[v]` (with a tiny `EPS` so 3.3 vs 0.1 + 3.2 is a tie, not an improvement) then update `dist[v]`, `prev[v] = u`, push v. |
| `pathTo(target, path)` | Follow `prev[]` from target back to source pushing on a **stack**, then pop everything → source … target. |
| `distanceTo`, `previousOf`, `source` | Accessors. |
| `countShortcutPairs(map)` | Runs Dijkstra from every place and counts pairs where it beats the direct value (62). |

Why we need it: OSRM gives the fastest route, so for 62 ordered pairs a detour through another place
is shorter (Food Street → Delhi Gate: direct 7.5 km, via Badshahi Mosque 6.6 km).

### `NearbyGraph.h/.cpp` – the undirected zones graph
`build(map, R)`: for each unordered pair a < b, link them if `min(dist(a,b), dist(b,a)) ≤ R`; the
weight stored is the average of the two directions (used only by Prim). Each link is added to **both**
lists (`addLink`).

| Function | What it does |
|---|---|
| `findZonesRecursive(zoneOf)` | `zoneOf[] = −1`; for each place still −1, start `dfsVisit` with a new zone number. Returns the number of zones. |
| `dfsVisit(place, zone, zoneOf)` | Recursive DFS: label the place, recurse into unlabelled neighbours. |
| `findZonesIterative(zoneOf)` | Same result with our `Stack` instead of recursion (label when pushed). |
| `dfsOrderRecursive` / `dfsOrderIterative` | The visiting order from one place. The iterative version pushes neighbours in **reverse** so they are popped in list order – that is why both orders are identical (tested). Trace prints the stack. |
| `bfsHops(from, to, path, trace)` | BFS with our `Queue`; `hops[]` and `parent[]`; stops once `to` is reached; path rebuilt with a stack. −1 if the places are in different zones. Trace prints each dequeue and what it enqueues. |
| `primMST(edges)` / `primFrom` | Prim with our heap (lazy deletion again). Started from every place not yet in a tree → a spanning **forest** with `n − zones` links. |
| `edgeCount`, `areLinked`, `neighbours`, `radius` | Helpers. |

At R = 2 km there are 12 links and 10 zones (listed in the PRD and checked by test 8).

---

## 4. core/ – planning, sorting, searching, reports

### `FuelModel.h/.cpp`
`FuelSettings { kmPerLitre = 10, pricePerLitre = 270, averageSpeedKmh = 25 }` with
`litres(km) = km / kmPerLitre`, `cost(km) = litres × price`, `minutes(km) = km / speed × 60`, `isValid()`.

### `StopSelection.h/.cpp`
The chosen stops (`DynArray<int>`, in the order they were added) plus a `Stack<int>` history.
`add` pushes on the stack; `remove` only removes from the array; `undoLast` pops until it finds a
place that is still chosen (entries for places already removed by hand are skipped), then removes it.

### `RoutePlanner.h/.cpp`
Types: `TripRequest`, `Leg { from, to, km, path }`, `RouteResult { order, legs (LinkedList), totals,
search counters }`, `ComparisonRow`. Constants `MAX_EXACT_STOPS = 8`, `MAX_TRACE_STOPS = 4`.

| Function | What it does |
|---|---|
| `validateTrip` / `validateStops` | Prints every problem: no/invalid start, invalid end, start = end for one-way, fuel ≤ 0, no stops, > 8 stops, unknown stop, duplicate stop, stop equal to start/end. |
| `prepare(request, errors)` | Validate; fill `pointPlace[]` (P0 = start, P1..Pk = stops, Pk+1 = end); allocate the backtracking arrays; `buildTable`. |
| `buildTable` | One Dijkstra run per point → `table[a][b]` = shortest km between points. |
| `finishPoint` | 0 for a round trip, k+1 for one-way. |
| `solveExact(trace)` | Reset counters, `bestKm = ∞`, call `backtrack(0, 0, 0.0)`, then `evaluate` the best order. |
| `backtrack(depth, last, km)` | **Base case**: all k stops placed → `finishTour`. Otherwise try every unused stop with `tryNextStop`. |
| `tryNextStop(depth, last, km, p)` | `newKm = km + table[last][p]`. If `newKm ≥ bestKm` → **prune** (the rest can only add distance). Else **choose** (`used[p] = true`, `current[depth] = p`), **explore** (`backtrack(depth+1, p, newKm)`), **un-choose** (`used[p] = false`). |
| `finishTour(last, km)` | Add the drive to the finish point; if better, copy `current[]` into `best[]`. |
| `nearestOrder(from, candidates, out)` | Greedy: repeatedly move to the closest remaining candidate (ties → first in the list). |
| `solveNearestNeighbour` | `nearestOrder` from P0 over all stops. |
| `typedOrder` | Enqueue the stops in typed order, dequeue them into the order. |
| `zonePlan(zones, zoneOfStop)` | Find zones (DFS); from the current point pick the nearest remaining stop, take all remaining stops of **its zone**, order them greedily, continue from the last one. |
| `evaluate(order, method)` | Build start, stops…, finish; for each consecutive pair run Dijkstra, store km and path in a `Leg`, add it to the list; compute totals with `FuelSettings`. |
| `compareRoutes` | Three `ComparisonRow`s (extra km / Rs / % compared with exact), sorted by km with `insertionSort` on `SortRecord`s. |

Asymmetry matters here: `table[a][b] ≠ table[b][a]`, so A→B→C and C→B→A are different tours and
backtracking tries both.

### `Sorting.h/.cpp`
`SortRecord { id, key, group }`. `comesBefore(a, b, mode)`: by key (or by group, then key), ties by
id – so the order is always fully defined.

* `bubbleSort`: passes that swap neighbours; stops early when a pass swaps nothing.
* `insertionSort`: take item i, shift bigger items right, drop it in the gap.
* `mergeSort` → `mergeSortRange` (split at mid, sort halves recursively) → `mergeRanges` (merge into a
  temp array, take the **left** item on ties to stay stable, copy back).
Each returns the number of comparisons.

### `Searching.h/.cpp`
* `buildDistanceList(map, start, records)`: one Dijkstra run, one record per other place.
* `linearSearchFirstGreater`: scan from the left.
* `binarySearchFirstGreater`: keep `[low, high)`; if `key[mid] > x` the answer is at mid or left
  (`high = mid`), else right (`low = mid + 1`). The answer index = number of places within x km.
* `kNearest`: insert every place into the heap, extract k times.

### `Benchmark.h/.cpp`
`nextRandom(seed)`: our own linear congruential generator. `makeRandomRecords`, `benchmarkSorts(size)`
(same data copied three times, each sort timed with `std::chrono::steady_clock`), `runBenchmark`,
`printBenchmark` (also says whether the three outputs are identical).

### `Report.h/.cpp`
Only formatting. `printRoute` (order, legs with "via" paths, totals, search counters),
`printComparison`, `printZonePlan`, `printZones`, `printBothDirections`, `printPlacesWithin`,
`printKNearest`, `printPlaceList`, `printAlphabetical`, `printMapSummary`, `printFullPlan` (runs all
four methods and prints everything). Uses only `ostream` member functions (`setf`, `precision`,
`width`) – no `<iomanip>`.

---

## 5. console/

* `main.cpp`: `findMapFile`, `loadFromFile`, then `ConsoleMenu::run()`.
* `ConsoleMenu`: holds the map, an `AVLTree` of names, the `NearbyGraph`, the radius and fuel settings.
  * `readLine`, `readPlace` (a number 0–19, an exact name via the AVL tree, or a unique partial name),
    `readNumber` (blank keeps the default), `readYesNo`.
  * `readStops`: uses `StopSelection`; typing `u` undoes the last stop.
  * Menu options 1–10 call the matching `Report` / core functions. Options 9 and 10 are the trace modes.

## 6. gui/ (no algorithms)

* `main.cpp`: finds the map (next to the .exe first, else asks with a file dialog) and opens the window.
* `MainWindow`: builds the widgets; every button calls a core function and shows its text.
  Ticking a place calls `StopSelection::add/remove`; *Undo* calls `undoLast`; the slider rebuilds the
  `NearbyGraph`; *Plan route* builds a `TripRequest`, calls `RoutePlanner`, shows `printFullPlan`
  and gives the exact `RouteResult` to the map.
* `MapWidget`: projection `x = (lon − minLon)·cos(lat₀)`, `y = maxLat − lat`, scaled to fit, then zoom
  and pan. Draws nearby links, zone halos, the route (one segment per Dijkstra path step, with an
  arrow), dots, badges and labels (a simple greedy placement so labels do not overlap). Clicking a dot
  emits `placeClicked`.

## 7. tests/core_tests.cpp

`check(ok, text)` and `checkKm(actual, expected, text)` (tolerance 0.1 km). Groups: loading, loader
errors, direct distances and asymmetry, Dijkstra, round trip, one-way, validation, eight stops with
timing, zones / DFS / BFS / Prim, heap, AVL, sorts, searches, linear structures and undo.
Exit code 0 means every check passed.
