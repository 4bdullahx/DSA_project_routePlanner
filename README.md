# Lahore City Route Planner

CS2003 Data Structures & Algorithms capstone project (FAST).

A group of students visiting Lahore picks the places they want to see (Walled City sights, food
streets, malls, Minar-e-Pakistan, ...), chooses a start place, and the program returns **the order of
visits and the driving route that uses the least petrol**, with total distance, litres, fuel cost and
an estimated driving time.

* One city (Lahore), 20 places, distances from OpenStreetMap data (see [Data source](#data-source)).
* Trip types: **round trip** (back to the start) or **one-way** (finish at a chosen place, e.g. the airport).
* Fuel model: `litres = km / km_per_litre`, `cost = litres × price_per_litre`,
  `time = km / average_speed`. Defaults: 10 km/l, Rs 270 per litre (**replace with today's price**),
  25 km/h. Shortest distance = least petrol = cheapest trip.
* Lahore has one-way streets, so the distance table is a **directed graph** (A→B ≠ B→A) and
  choosing the order of stops is the **asymmetric travelling-salesman problem**.

## Business scenario

Tourism and student group travel: a group with one car and a fuel budget wants to see as many sights
as possible in a day without wasting petrol. The planner shows the best order, how much it saves
compared with the order they first thought of, and a "zone by zone" day plan.

## Architecture

```
core/      Pure C++ logic. NO Qt. All data structures and algorithms (this is what we explain).
console/   Text menu using core/ (works without Qt; used for tests, trace mode and the viva).
gui/       Thin Qt 6 Widgets layer: collects input and displays results. No algorithms.
data/      lahore_map.txt (20 places and the 20 x 20 directed distance table).
tests/     core_tests.cpp: plain console tests for core/ (no framework).
docs/      Walkthrough, trace exercises, viva questions, design justification.
```

The GUI and the console call **the same core/ functions**. Core functions that produce text write to
a `std::ostream&`; the console passes `std::cout`, the GUI passes a string stream and shows the text.

`core/` compiles with plain g++ and uses no STL containers (only `iostream`, `fstream`, `cmath`,
`cstring`, `chrono` for benchmarking, and `std::string` for place names):

```
g++ -std=c++17 -Wall -Wextra core/*.cpp tests/core_tests.cpp -o core_tests
./core_tests data/lahore_map.txt
```

## Features by module

### Module 1: Linear structures
| Feature | File(s) |
|---|---|
| Dynamic array (doubles its capacity when full): place list, chosen stops, orders, paths | `core/DynArray.h` |
| Linked list: adjacency lists of both graphs, the route as a list of legs | `core/LinkedList.h` |
| Stack: path rebuild from `previous[]`, iterative DFS, undo last stop | `core/Stack.h`, `core/StopSelection.*` |
| Queue: BFS, "order as typed" list of stops still to visit | `core/Queue.h` |

### Module 2: Hierarchical structures
| Feature | File(s) |
|---|---|
| Min-heap / priority queue: Dijkstra, Prim, k nearest places | `core/MinHeap.*` |
| AVL tree keyed by place name (rotations, lookup, alphabetical in-order list) | `core/AVLTree.*` |

### Module 3: Graphs
| Feature | File(s) |
|---|---|
| Directed driving graph as adjacency matrix **and** adjacency list, memory comparison | `core/CityMap.*` |
| Dijkstra with our heap; path rebuilt with our stack; stop-to-stop table | `core/Dijkstra.*`, `core/RoutePlanner.*` |
| Nearby (zones) graph, radius R (1–5 km), DFS recursive + iterative, BFS hops | `core/NearbyGraph.*` |
| Prim's minimum spanning forest on the nearby graph (extra analysis) | `core/NearbyGraph.*` |

### Module 4: Data processing
| Feature | File(s) |
|---|---|
| Exact best order: recursion + backtracking + pruning (max 8 stops) | `core/RoutePlanner.*` |
| Nearest-neighbour heuristic and % difference from exact | `core/RoutePlanner.*` |
| Bubble, insertion and merge sort; benchmark on 100 / 1,000 / 5,000 values | `core/Sorting.*`, `core/Benchmark.*` |
| Binary vs linear search ("first place farther than X km", "within X km") | `core/Searching.*` |
| Input validation (unknown place, duplicates, start = end, bad fuel numbers, > 8 stops) | `core/RoutePlanner.cpp` `validateTrip` |
| Text reports shared by console and GUI | `core/Report.*` |

### Views
* Plan a trip: best order, every leg with the places driven through (e.g. "Anarkali Bazaar → Food
  Street → Lahore Fort"), totals, a comparison table (exact vs nearest neighbour vs order as typed,
  with money saved) and a zone-by-zone day plan.
* Shortest drive between two places, **both directions side by side** (shows the one-way effect).
* Places within X km of the start (sorted list + binary search) and k nearest (heap).
* Zones for any radius R (DFS), nearby hops (BFS), Prim forest.
* Sorting benchmark.
* **Trace mode**: Dijkstra step by step (heap contents and distance table), and the backtracking
  recursion tree for up to 4 stops.

## How to build and run

### Qt Creator (recommended)
1. Open `CMakeLists.txt` in Qt Creator.
2. Choose the kit **Desktop Qt 6.11.1 MinGW 64-bit** and press *Configure Project*.
3. Press **Run** (Ctrl+R). The default run target is **`lahoreplanner`** (the GUI).

How the default is set: the GUI target is marked with `FOLDER "qtc_runnable"` in `CMakeLists.txt`.
When a project has targets in that folder, Qt Creator automatically creates run configurations only
for them, so `lahoreplanner` is the one that runs. To run the console or the tests inside Qt Creator:
*Projects → Run → Add… → lahoreplanner_console* (tick **Run in terminal**, because it reads input)
or *core_tests*.

### Command line (Windows, Qt's MinGW)
Use a terminal where Qt's MinGW comes first on `PATH`:

```powershell
$env:PATH = "C:\Qt\Tools\mingw1310_64\bin;C:\Qt\Tools\Ninja;C:\Qt\Tools\CMake_64\bin;" + $env:PATH
```

```powershell
cmake -S . -B build -G Ninja -DCMAKE_PREFIX_PATH=C:/Qt/6.11.1/mingw_64
```

```powershell
cmake --build build
```

```powershell
.\build\core_tests.exe
```

```powershell
.\build\lahoreplanner_console.exe
```

The build copies `data/lahore_map.txt` to `build/data/`. The programs look for the map next to the
program, in `data/`, `../data/`, `../../data/`, and finally in the source folder. You can also pass
its path as the first argument of the console program or the tests. `ctest --test-dir build` runs the
tests too.

The console programs have the MinGW runtime linked in (`-static`), so they run from any terminal. To
run the GUI outside Qt Creator, copy the Qt DLLs next to it once:

```powershell
C:\Qt\6.11.1\mingw_64\bin\windeployqt.exe .\build\lahoreplanner.exe
```

### Using the GUI
* Left panel: start place, round trip / one-way (the end box is only enabled for one-way), category
  filter, a name box (type a name, Enter adds it, looked up in the AVL tree), the place list with tick
  boxes, *Undo last stop*, fuel economy / price / speed, the zone radius slider, **Plan route**.
* Centre: the map. Dots are coloured by category, grey lines are nearby links, shaded halos are zones,
  the route is red with arrows (the graph is directed), S = start, E = end, 1..n = visit order.
  Click a dot to add or remove it; mouse wheel zooms (useful for the Walled City), drag pans,
  double-click resets.
* Right: tabs *Results*, *Zones*, *Explore*, *Graph*, *Sorting benchmark*, *Algorithm trace*.
  *Help → About* shows the data credits.

## Tests (`core_tests`)

All 59 checks pass, including every case required by the brief:

1. The map loads 20 places and 380 directed distances; the diagonal is 0 (plus loader error cases).
2. Lahore Fort → Badshahi Mosque = 3.3 km, Badshahi Mosque → Lahore Fort = 2.1 km.
3. Dijkstra Food Street → Delhi Gate = 6.6 km via Badshahi Mosque (direct 7.5); Delhi Gate → Food Street = 3.4 km.
4. Dijkstra Airport → Gaddafi Stadium = 9.6 km via MM Alam Road (direct 10.8).
5. Round trip from Lahore Fort via Badshahi Mosque, Anarkali Bazaar, Liberty Market, Packages Mall:
   exact 42.0 km (Badshahi → Liberty → Packages → Anarkali); typed order and nearest neighbour 43.2 km.
6. One-way Railway Station → Lahore Fort via Lahore Museum, Food Street, Minar-e-Pakistan: exact
   10.9 km (Museum → Minar → Food Street).
7. Eight stops from Lahore Fort: exact 67.5 km, nearest neighbour 69.6 km, exact search under 2 s
   (about 1.5 ms).
8. Nearby graph at R = 2 km has the 10 expected zones (recursive and iterative DFS agree).
9. Heap pops in sorted order; AVL stays balanced after inserting the 20 names alphabetically; all sorts
   agree; binary search agrees with linear search.

## Data source

* Map data © [OpenStreetMap contributors](https://www.openstreetmap.org/copyright), licensed under the
  **ODbL**. Driving distances were computed with the public **OSRM** demo server
  (router.project-osrm.org, car profile), which routes over OpenStreetMap road data. This credit is
  also shown in the GUI's *About* box.
* `data/lahore_map.txt`: `PLACE name category lat lon` lines and `DIST from d1 … d20` lines
  (row = from, column = to, km rounded to 0.1). Underscore in a name = space.

## Assumptions and limitations

1. The data is **directed**. On average the two directions of a pair differ by about 12 % (difference
   ÷ the longer direction); 6 pairs differ by more than 50 % because of one-way streets.
2. OSRM returns the **fastest** route, not necessarily the shortest, and it has no live traffic.
   Values can differ from Google Maps.
3. In **62 of the 380** ordered pairs, going through another listed place is shorter than the direct
   value (e.g. MM Alam Road → Badshahi Mosque is 14.6 km direct but 12.2 km via Fortress Stadium), so
   the program always uses Dijkstra on the table and never assumes the direct value is shortest.
4. Coordinates are approximate and used **only** to draw the map; OSRM snapped each point to the
   nearest drivable road (up to about 570 m for the airport). Spot-check some distances on a map
   before the demo.
5. Only 20 hand-picked places; no junction-level road network.
6. Constant fuel consumption and constant average speed on every road.
7. The exact search is limited to 8 stops (8! = 40,320 orders).

## Documentation

* [docs/WALKTHROUGH.md](docs/WALKTHROUGH.md): file-by-file, function-by-function explanation.
* [docs/TRACE_EXERCISES.md](docs/TRACE_EXERCISES.md): hand-trace exercises with answers.
* [docs/VIVA_QUESTIONS.md](docs/VIVA_QUESTIONS.md): likely viva questions and "modify this live" tasks.
* [docs/DESIGN_JUSTIFICATION.md](docs/DESIGN_JUSTIFICATION.md): what we used, what we did not use, and why.

## Group

| Name | Roll number |
|---|---|
| _Member 1_ | _xxL-xxxx_ |
| _Member 2_ | _xxL-xxxx_ |
| _Member 3_ | _xxL-xxxx_ |
| _Member 4 (optional)_ | _xxL-xxxx_ |

Every member is expected to be able to explain, trace and modify **all** of the code.
