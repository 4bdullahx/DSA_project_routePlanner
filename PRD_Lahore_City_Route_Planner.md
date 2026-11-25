# PRD: Lahore City Route Planner (CS2003 Data Structures & Algorithms Capstone)

You are building a university capstone project for a group of 3–4 FAST students. Marks come 100% from a live viva where **every member must individually explain, trace and modify the code**, so the code must be simple, hand-written and explainable. The GUI carries zero marks, but it must be clear and easy to demo.

This is a **new, separate project** (not the inter-city planner). Start from an empty folder.

## 1. Product

A group of students visiting Lahore picks the places they want to see (Walled City sights, famous food spots, malls, Minar-e-Pakistan, etc.), chooses a starting place, and the app returns **the order of visits and the driving route that uses the least petrol**, with total distance, litres, fuel cost and an estimated driving time.

- **Scope: one city only (Lahore), 20 places.** No multi-city support.
- **Trip types:** (a) one-way, with a chosen end place (for example, finish at the airport); (b) round trip, returning to the start place.
- **Fuel model:** litres = km / km_per_litre; cost = litres × petrol_price_per_litre. The user can edit km_per_litre (default 10 km/l, city driving) and petrol price per litre (default Rs 270; the user should replace it with today's price). Estimated driving time = km / average_city_speed (default 25 km/h, editable). Assumption: constant consumption and speed on every road; no live traffic.
- Distance is the proxy for petrol, so the shortest total driving distance is the cheapest trip.

**What makes this different from a between-cities planner:** Lahore has one-way streets, so the distance from A to B is often different from B to A. The data is therefore a **directed graph**, and finding the best order of stops is the **asymmetric** travelling-salesman problem. Design, explain and test with this in mind (for example, Delhi Gate → Food Street is 3.4 km but Food Street → Delhi Gate is 6.6 km).

## 2. Architecture rule (most important)

```
core/      Pure C++ logic. NO Qt, NO GUI code. This is what we explain in class.
console/   Small text menu that uses core/ (works without Qt, used for tests and the viva).
gui/       Thin Qt 6 Widgets layer. Only displays results and collects input. Never contains algorithms.
data/      lahore_map.txt (places and driving distances)
tests/     Console tests for core/
docs/      Viva and design documents
```

- core/ must compile and run with plain g++ (no Qt headers anywhere in core/).
- The GUI and console both call the same core/ functions.
- Language: C++ at lab level (classes, pointers, new/delete, recursion, arrays). No template tricks, no lambdas, no `auto` abuse.
- **No STL containers in core/** (no vector, map, set, queue, stack, priority_queue, list, sort). Write our own dynamic array, linked list, stack, queue, min-heap and sorting. Allowed: iostream, fstream, cmath, cstring, chrono (for benchmarking only), and std::string only for place names.
- Short functions, clear names, a one-line comment saying what each function does. Every function must be traceable on paper.

## 3. Map data (OpenStreetMap-derived) — already prepared

Use the supplied file `data/lahore_map.txt`. Do **not** download or invent other data.

**What it is:** 20 places in Lahore and a 20 × 20 table of driving distances between them (km, rounded to 0.1). The distances were produced by the OSRM routing engine (router.project-osrm.org, car profile), which routes over OpenStreetMap road data. The table is **directed**: row = from, column = to.

**The 20 places (order matters, it is the row/column order of the table):** Allama_Iqbal_Airport, Gaddafi_Stadium, Liberty_Market, MM_Alam_Road, Packages_Mall, Emporium_Mall, Fortress_Stadium, Lahore_Zoo, Railway_Station, Lakshmi_Chowk, Anarkali_Bazaar, Lahore_Museum, Data_Darbar, Delhi_Gate, Wazir_Khan_Mosque, Lahore_Fort, Badshahi_Mosque, Minar_e_Pakistan, Shalimar_Gardens, Food_Street (the Fort Road Food Street).

Categories used for filtering: heritage, food, shopping, mall, landmark, transport.

**File format** (lines starting with `#` and blank lines are ignored; underscore stands for a space in names; the loader and GUI show names with spaces):

```
PLACE Lahore_Fort heritage 31.5882 74.3142
DIST Lahore_Fort 15.9 ... (20 numbers, one per place, in PLACE order; the entry for itself is 0.0)
```

- `PLACE name category lat lon` — coordinates are approximate hand-entered points used **only** to draw the map in the GUI. Algorithms never use them.
- `DIST from d1 d2 ... d20` — driving km from `from` to each place in PLACE order. There is exactly one DIST line per place.
- Loader requirements: skip comments; check there are exactly 20 PLACE and 20 DIST lines and 20 numbers per DIST line; check the diagonal is 0 and every other value is positive; reject unknown names; print a clear error with the line number; report "20 places, 380 directed distances loaded".

**Facts to keep in README/docs (be honest in the viva):**

1. Source: © OpenStreetMap contributors, ODbL licence (https://www.openstreetmap.org/copyright). Distances computed with the public OSRM demo server. Credit this in the README and in the GUI "About" box.
2. The data is directed. On average the two directions of a pair differ by about 12%, and some pairs differ by more than 50% because of one-way streets.
3. OSRM returns the *fastest* route, not necessarily the shortest, and it has no live traffic. Values can differ from Google Maps.
4. In 62 of the 380 ordered pairs, going through another listed place is shorter than the listed direct value (example: MM Alam Road → Badshahi Mosque is 14.6 km direct but 12.2 km via Fortress Stadium). Dijkstra must therefore be used on the table; never assume the direct value is the shortest.
5. Coordinates are approximate and OSRM snaps each to the nearest drivable road (up to about 570 m for the airport). Some distances should be spot-checked on a map before the demo.
6. Only 20 hand-picked places; no junction-level road network.

## 4. Graph model

- **Main graph (driving graph):** complete directed graph on the 20 places, edge weight = the DIST value. Store it as an **adjacency matrix** (it is dense: 380 of 380 possible edges) and also build an **adjacency list** (linked lists) from it. Print a memory comparison and explain in `DESIGN_JUSTIFICATION.md` why the matrix is the natural choice here.
- **Nearby graph (zones graph):** undirected graph on the same places where two places are joined if `min(dist(a,b), dist(b,a)) <= R` km. R is user-adjustable (default 2 km, slider 1–5 km). Built as an adjacency list. At R = 2 km it gives these 10 zones: {Airport}, {Gaddafi Stadium, Liberty Market, MM Alam Road}, {Packages Mall}, {Emporium Mall}, {Fortress Stadium}, {Lahore Zoo}, {Railway Station, Delhi Gate, Lakshmi Chowk}, {Anarkali Bazaar, Data Darbar, Lahore Museum}, {Wazir Khan Mosque, Badshahi Mosque, Food Street, Minar-e-Pakistan, Lahore Fort}, {Shalimar Gardens}.

## 5. Required topics (all four modules covered)

**P0 = must be perfect and fully traceable; P1 = should have; P2 = only if time remains.**

### Module 1 — Linear structures
- **P0 Dynamic array** (`DynArray`): holds the place list and the selected stops; doubles its capacity when full.
- **P0 Linked list**: the adjacency list of the nearby graph and driving graph, and the final route as a list of legs.
- **P0 Stack**: rebuilds a path from the `previous[]` array (pop gives start → end order), powers iterative DFS, and implements "undo last added stop" in the GUI/console.
- **P0 Queue**: used by BFS and for the list of stops still to visit.

### Module 2 — Hierarchical structures
- **P0 Min-heap (priority queue)**: hand-written, used inside Dijkstra to pick the nearest unvisited place; also used for "k nearest places to the start" (pop k times).
- **P1 AVL tree** keyed by place name (with rotations): lookup of a typed name and an alphabetical in-order listing. If time is short, use a BST instead and say so in DESIGN_JUSTIFICATION.md.

### Module 3 — Graphs
- **P0 Graph representation** as described in section 4, with display of both forms and the memory comparison.
- **P0 Dijkstra** (with the min-heap) on the directed driving graph: shortest driving distance and the actual list of places passed through, rebuilt with the stack. Run it from each selected place to build the "stop-to-stop distance table" used by the route search.
- **P0 DFS** (recursive and iterative-with-stack versions) and **BFS** on the nearby graph: find the zones (connected components), and show how many "nearby hops" separate two places.
- **P2 Prim's MST** on the nearby graph with symmetrised weights (average of the two directions), shown only as an extra analysis; MST does not apply to the directed driving graph, and the docs must say so. Kruskal and Bellman-Ford are NOT needed (justify in docs).

### Module 4 — Data processing
- **P0 Recursion / backtracking:** exact best order of stops. Using the Dijkstra stop-to-stop table, recursively try every order of the selected stops, prune any partial route already longer than the best found, keep the best. Because distances are asymmetric, A→B→C and C→B→A are different tours and both must be tried. Limit to at most 8 stops (8! = 40,320 orders) and warn above that.
- **P0 Nearest-neighbour heuristic:** fast greedy order for comparison, with the percentage difference from the exact answer.
- **P0 Sorting + benchmarking:** hand-written bubble sort, insertion sort and merge sort (or quick sort) to rank places by distance from the start, by category, and to sort alternative routes by cost; a benchmark option that times each sort on random arrays of 100/1,000/5,000 values and prints a table.
- **P0 Searching:** binary search on the sorted distance list ("first place farther than X km", "places within a budget of X km") and linear search for comparison; AVL/BST lookup by name if built.

### Justification (required by the brief)
Create `docs/DESIGN_JUSTIFICATION.md` stating what was used and why, and what was deliberately **not** used and why (examples: B-tree omitted because the data is small and in memory; Kruskal omitted; Bellman-Ford omitted because all weights are positive; STL containers avoided so every structure is ours to explain).

## 6. Behaviour details

- Input: start place, optional end place (one-way), the places to visit, trip type, fuel economy, price, average speed.
- Output: the visiting order, then for each leg the places driven through (from Dijkstra) and km, then totals: distance, litres, fuel cost, estimated time. Mark clearly when a leg goes through another listed place (for example, "Food Street → Badshahi Mosque → Delhi Gate").
- Comparison table: exact best order vs nearest-neighbour order vs the order the user typed, with km, litres, cost and money saved.
- Validate input: unknown place, duplicate stops, start equals end for one-way, zero or negative fuel numbers, more than 8 stops.
- Extra views: "shortest drive between two places" (both directions side by side, to show the one-way effect), "places within X km of the start" (sorted list + binary search), "zones" (DFS components with the R slider), "group stops by zone" (visit all stops of one zone before moving on, as a suggested day plan).
- **Trace mode** in the console: prints the internal state of Dijkstra (heap contents, distance table) at each step, and the backtracking recursion tree for up to 4 stops, so members can narrate it in the viva.

## 7. GUI (Qt 6 Widgets, thin layer)

- Left panel: start place dropdown, end place dropdown (disabled for round trip), place list with checkboxes and a category filter, fuel economy / price / speed boxes, one-way/round-trip radio buttons, the zone radius slider, "Plan route" button, "Undo last stop".
- Centre: a map of Lahore drawn with QPainter from the PLACE lat/lon (equirectangular scaling is fine): a dot and label per place coloured by category, the nearby-graph links in light grey, zones shown by colour, and the chosen route in a bold colour with numbered stops and direction arrows (because the graph is directed). Clicking a dot toggles that place.
- Right/bottom: results panel (order, legs, totals, comparison table). Extra tabs: "Zones", "Sorting benchmark", "Algorithm trace".
- Keep it clean and readable; no heavy styling. The GUI contains no algorithm code.

## 8. Build, tests, layout

- CMake project, Qt 6.11 (MinGW 64-bit) on Windows, builds in Qt Creator. Targets: `lahoreplanner` (GUI, **default run target**), `lahoreplanner_console`, `core_tests`. Windows path example: D:\FAST_BA\5th sem\DSA_lab\. Make sure the default run target is `lahoreplanner`.
- `core_tests` (plain console, no frameworks, compare distances with a tolerance of 0.1 km) must check at least:
  1. The map loads 20 places and 380 directed distances, the diagonal is 0.
  2. Direct distances: Lahore Fort → Badshahi Mosque = 3.3 km and Badshahi Mosque → Lahore Fort = 2.1 km (asymmetry is preserved).
  3. Dijkstra Food Street → Delhi Gate = 6.6 km via Badshahi Mosque (direct value is 7.5 km), and Delhi Gate → Food Street = 3.4 km.
  4. Dijkstra Airport → Gaddafi Stadium = 9.6 km via MM Alam Road (direct value 10.8 km).
  5. Round trip from Lahore Fort visiting Badshahi Mosque, Anarkali Bazaar, Liberty Market, Packages Mall: exact best total = 42.0 km with order Badshahi Mosque → Liberty Market → Packages Mall → Anarkali Bazaar; the order as typed and the nearest-neighbour order both give 43.2 km.
  6. One-way trip Railway Station → Lahore Fort via Lahore Museum, Food Street, Minar-e-Pakistan: exact best = 10.9 km with order Lahore Museum → Minar-e-Pakistan → Food Street.
  7. Eight stops (Liberty Market, Packages Mall, Emporium Mall, Shalimar Gardens, Lahore Zoo, Gaddafi Stadium, Data Darbar, MM Alam Road) from Lahore Fort as a round trip: exact best = 67.5 km and nearest-neighbour = 69.6 km, and the exact search finishes in under 2 seconds.
  8. The nearby graph at R = 2 km has the 10 zones listed in section 4.
  9. The heap pops in sorted order; AVL (if built) stays balanced after inserting the 20 names in alphabetical order; every sort gives the same output; binary search agrees with linear search.
- Layout: `CMakeLists.txt, README.md, core/, console/, gui/, data/, tests/, docs/`.

## 9. Documentation (needed for the viva)

- `README.md` (public Git repo requirement): project overview and business scenario (tourism / student group travel in Lahore), architecture overview (core/console/gui), feature breakdown by module with file names, how to build and run, data source and OSM/ODbL credit, assumptions and limitations (section 3 facts), group credits (placeholders for 3–4 names and roll numbers).
- `docs/WALKTHROUGH.md`: file-by-file and function-by-function explanation in simple language.
- `docs/TRACE_EXERCISES.md`: 8–10 small hand-trace exercises with answers (heap insert/extract, Dijkstra on a 5-place subgraph, BFS queue, DFS stack, backtracking on 3 stops with asymmetric distances, merge sort, AVL rotation).
- `docs/VIVA_QUESTIONS.md`: 40+ likely questions with short answers and "modify this live" tasks (for example: change the zone radius rule, add a sixth category, make distances symmetric, add a new place, change the weight from distance to time).
- `docs/DESIGN_JUSTIFICATION.md` as in section 5.
- Make sure each member can explain all of it: do not split understanding by person.

## 10. How to work

1. First read this PRD and propose the file/class list; wait for approval.
2. Build `core/` first with its tests (P0 items), then the console driver, then the GUI, then documentation. Compile and run tests after each module.
3. Keep functions short (about 40 lines or fewer); prefer simple loops over clever tricks.
4. After finishing, run all tests and report results, then list anything not completed from P1/P2.
5. Do not change `data/lahore_map.txt`.

## 11. Deadline

Submission (zip of source + public Git repo link with README) by **29 November 2026**. Demos run 30 November – 4 December 2026.
