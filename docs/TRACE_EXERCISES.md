# Hand-Trace Exercises (with answers)

Do each exercise on paper first, then check the answer. Where possible, the numbers come from the
real map, so you can confirm them in the program (console trace modes 9 and 10, or the GUI's
*Algorithm trace* and *Zones* tabs).

Place ids used below (row/column order of the map file):
`0 Airport, 1 Gaddafi Stadium, 2 Liberty Market, 3 MM Alam Road, 4 Packages Mall, 5 Emporium Mall,
6 Fortress Stadium, 7 Lahore Zoo, 8 Railway Station, 9 Lakshmi Chowk, 10 Anarkali Bazaar,
11 Lahore Museum, 12 Data Darbar, 13 Delhi Gate, 14 Wazir Khan Mosque, 15 Lahore Fort,
16 Badshahi Mosque, 17 Minar-e-Pakistan, 18 Shalimar Gardens, 19 Food Street`

---

## Exercise 1 – Dynamic array growth (`DynArray::add`, `grow`)
A new `DynArray<int>` has capacity 4. We add 9 numbers. After which `add` calls does `grow()` run,
what is the capacity at the end, and how many items are copied in total by `grow()`?

**Answer.** `grow()` runs at the 5th add (4 → 8, copies 4 items) and at the 9th add (8 → 16, copies 8
items). Final capacity 16, size 9, 12 items copied. (Adding n items copies fewer than 2n items in
total, so `add` is O(1) amortised. The tests check 100 adds end at capacity 128.)

---

## Exercise 2 – Min-heap insert and extract (`MinHeap`)
Insert, in this order, items with keys 5, 3, 8, 1, 4 into an empty min-heap. Show the array after
every insert. Then call `extractMin()` twice and show the array after each call.

**Answer.**
| Step | Array (index 0 first) | What happened |
|---|---|---|
| insert 5 | [5] | |
| insert 3 | [3, 5] | 3 < parent 5 → swap |
| insert 8 | [3, 5, 8] | 8 > parent 3, stays |
| insert 1 | [1, 3, 8, 5] | put at index 3; parent (1) is 5 → swap → index 1; parent (0) is 3 → swap |
| insert 4 | [1, 3, 8, 5, 4] | index 4, parent (1) is 3 → stays |
| extractMin → 1 | [3, 4, 8, 5] | last item 4 moves to the root; children 3, 8 → swap with 3; at index 1 child 5 > 4 → stop |
| extractMin → 3 | [4, 5, 8] | last item 5 moves to the root; children 4, 8 → swap with 4; stop |

---

## Exercise 3 – Dijkstra on a 5-place subgraph (`ShortestPaths::run`)
Use only these five places and their **direct** values (row = from):

| from \ to | Food St (S) | Lahore Fort (F) | Badshahi (B) | Wazir Khan (W) | Delhi Gate (D) |
|---|---|---|---|---|---|
| **S** | 0 | 0.1 | 3.2 | 4.9 | 7.5 |
| **F** | 0.1 | 0 | 3.3 | 5.1 | 7.6 |
| **B** | 2.0 | 2.1 | 0 | 1.9 | 3.4 |
| **W** | 2.2 | 2.3 | 1.8 | 0 | 2.1 |
| **D** | 3.4 | 3.5 | 3.4 | 2.1 | 0 |

Run Dijkstra from **S**. Give the order in which places become final, the final `dist[]` and `prev[]`,
and the path to D.

**Answer.**
| Pop | Relaxations that improve something | Heap afterwards (key order) |
|---|---|---|
| S (0) | F = 0.1, B = 3.2, W = 4.9, D = 7.5 (all via S) | F 0.1, B 3.2, W 4.9, D 7.5 |
| F (0.1) | none (0.1+3.3 = 3.4 > 3.2; 0.1+5.1 = 5.2 > 4.9; 0.1+7.6 = 7.7 > 7.5) | B 3.2, W 4.9, D 7.5 |
| B (3.2) | D: 3.2 + 3.4 = **6.6** < 7.5 → D = 6.6, prev B (W: 3.2+1.9 = 5.1 > 4.9) | W 4.9, D 6.6, D 7.5 |
| W (4.9) | none (4.9 + 2.1 = 7.0 > 6.6) | D 6.6, D 7.5 |
| D (6.6) | – | D 7.5 |
| D (7.5) | **stale** entry, D is already final → skipped | empty |

Final: dist S 0, F 0.1, B 3.2, W 4.9, D 6.6; prev F = S, B = S, W = S, D = B.
Path to D: S → B → D = **6.6 km** although the direct value is 7.5 km. This is exactly test 3.
(In the other direction, Delhi Gate → Food Street is 3.4 km: one-way streets.)

---

## Exercise 4 – Rebuilding a path with a stack (`ShortestPaths::pathTo`)
After Exercise 3, `prev[D] = B`, `prev[B] = S`, `prev[S] = −1`. Show the stack and the output.

**Answer.** Walk from D: push D, push B, push S (stack top → bottom: S, B, D). Pop until empty:
S, B, D → path **S → B → D**. Without the stack we would get the path backwards.

---

## Exercise 5 – BFS queue on the nearby graph (`NearbyGraph::bfsHops`)
At R = 2 km, zone 9 has these links (adjacency lists in this order):
`14: 16` · `15: 17, 19` · `16: 14, 19` · `17: 15, 19` · `19: 15, 16, 17`
(14 Wazir Khan, 15 Lahore Fort, 16 Badshahi, 17 Minar-e-Pakistan, 19 Food Street.)
Find the fewest nearby hops from Lahore Fort (15) to Wazir Khan Mosque (14). Show the queue.

**Answer.**
| Dequeue | Enqueue (new places) | Queue after |
|---|---|---|
| start | 15 | [15] |
| 15 (hops 0) | 17, 19 | [17, 19] |
| 17 (hops 1) | – (15, 19 already seen) | [19] |
| 19 (hops 1) | 16 | [16] |
| 16 (hops 2) | 14 | [14] → target reached, stop |

**3 hops**: Lahore Fort → Food Street → Badshahi Mosque → Wazir Khan Mosque (parents 14←16←19←15).
Why the links: e.g. Food Street–Badshahi is linked because min(3.2, 2.0) = 2.0 ≤ 2; Lahore
Fort–Badshahi is *not* linked because min(3.3, 2.1) = 2.1 > 2.

---

## Exercise 6 – DFS with a stack vs recursion (`dfsOrderIterative`, `dfsOrderRecursive`)
Same zone as Exercise 5. Run the **iterative** DFS from Food Street (19). The code pops a place, skips
it if visited, otherwise visits it and pushes its unvisited neighbours in **reverse** list order.
Show the stack after each visit. Then give the recursive DFS order.

**Answer.**
| Visit | Stack after (top first) |
|---|---|
| 19 | [15 16 17] (neighbours 15, 16, 17 pushed as 17, 16, 15) |
| 15 | [17 16 17] (15's unvisited neighbour 17 pushed) |
| 17 | [16 17] |
| 16 | [14 17] |
| 14 | [17] → then 17 is popped, already visited, skipped |

Order: 19, 15, 17, 16, 14 (Food Street, Lahore Fort, Minar-e-Pakistan, Badshahi, Wazir Khan).
Recursive DFS: visit 19 → first neighbour 15 → its first unvisited neighbour 17 → (15, 19 visited)
back to 15 → back to 19 → next neighbour 16 → 14. Same order 19, 15, 17, 16, 14 (the tests check
that both versions agree).

---

## Exercise 7 – Backtracking with pruning, 3 stops, asymmetric (`RoutePlanner::backtrack`)
One-way trip **Railway Station → Lahore Fort** visiting Lahore Museum (M), Food Street (S),
Minar-e-Pakistan (P). Dijkstra stop-to-stop table (row = from):

| from \ to | Rly (P0) | M (P1) | S (P2) | P (P3) | Fort (P4) |
|---|---|---|---|---|---|
| **Rly** | 0.0 | 3.4 | 3.3 | 3.9 | 3.4 |
| **M** | 3.4 | 0.0 | 5.5 | 6.2 | 5.6 |
| **S** | 6.6 | 5.6 | 0.0 | 1.2 | 0.1 |
| **P** | 7.2 | 6.2 | 1.2 | 0.0 | 1.3 |
| **Fort** | 6.7 | 5.7 | 0.1 | 1.3 | 0.0 |

Draw the recursion tree (stops tried in the order M, S, P). Mark complete tours and pruned branches.

**Answer** (this is exactly what console option 10 prints):
```
start Railway Station (0.0)
 -> M (3.4)
    -> S (8.9)
       -> P (10.1)
          -> Fort : complete 11.4   NEW BEST
    -> P (9.6)
       -> S (10.8)
          -> Fort : complete 10.9   NEW BEST
 -> S (3.3)
    -> M (8.9)
       -> P (15.1)  PRUNED (15.1 >= best 10.9)
    -> P (4.5)
       -> M (10.7)
          -> Fort : complete 16.3
 -> P (3.9)
    -> M (10.1)
       -> S (15.6)  PRUNED
    -> S (5.1)
       -> M (10.7)
          -> Fort : complete 16.3
```
Best: **Railway Station → Lahore Museum → Minar-e-Pakistan → Food Street → Lahore Fort = 10.9 km**
(test 6). 14 recursive calls, 4 complete tours, 2 pruned branches. Notice the asymmetry: S → P is 1.2
but going M → S costs 5.5 while S → M costs 5.6, so the reversed order of the same stops is a
different tour and must be tried separately.

---

## Exercise 8 – Nearest neighbour vs exact (`nearestOrder`)
Round trip from Lahore Fort (P0) visiting Badshahi (P1), Anarkali (P2), Liberty Market (P3),
Packages Mall (P4). Table (row = from):

| | P0 | P1 | P2 | P3 | P4 |
|---|---|---|---|---|---|
| **P0 Fort** | 0.0 | 3.3 | 6.2 | 14.0 | 19.2 |
| **P1 Badshahi** | 2.1 | 0.0 | 3.8 | 11.6 | 16.9 |
| **P2 Anarkali** | 4.3 | 4.5 | 0.0 | 9.0 | 14.3 |
| **P3 Liberty** | 12.7 | 12.7 | 9.3 | 0.0 | 8.7 |
| **P4 Packages** | 18.4 | 17.8 | 14.1 | 8.9 | 0.0 |

Find the nearest-neighbour tour and compare it with the exact order P1, P3, P4, P2.

**Answer.** From P0 the closest is P1 (3.3); from P1 → P2 (3.8); from P2 → P3 (9.0); from P3 → P4
(8.7); back P4 → P0 (18.4). Total 3.3 + 3.8 + 9.0 + 8.7 + 18.4 = **43.2 km**.
Exact: 3.3 + 11.6 + 8.7 + 14.1 + 4.3 = **42.0 km** (test 5). Greedy is 1.2 km (2.9 %) worse because
it leaves the long drive back from Packages Mall (18.4 km) for the end.

---

## Exercise 9 – Merge sort (`mergeSort`)
Sort the direct distances from Lahore Fort: [3.3, 0.1, 7.6, 5.1, 1.3, 5.0]
(Badshahi, Food Street, Delhi Gate, Wazir Khan, Minar, Data Darbar). Show the splits, merges and the
number of comparisons.

**Answer.** mid = 6/2 = 3.
* Left [3.3, 0.1, 7.6] → [3.3] and [0.1, 7.6]; [0.1] + [7.6] → [0.1, 7.6] (1 comparison);
  [3.3] + [0.1, 7.6] → [0.1, 3.3, 7.6] (2 comparisons).
* Right [5.1, 1.3, 5.0] → [5.1] and [1.3, 5.0] → [1.3, 5.0] (1); merge → [1.3, 5.0, 5.1] (2).
* Final merge of [0.1, 3.3, 7.6] and [1.3, 5.0, 5.1]: take 0.1, 1.3, 3.3, 5.0, 5.1 (5 comparisons),
  then copy 7.6.

Result [0.1, 1.3, 3.3, 5.0, 5.1, 7.6], **11 comparisons**.

---

## Exercise 10 – AVL rotations (`AVLTree::insert`, `rebalance`)
(a) Insert keys in order: anarkali, badshahi, data darbar, delhi gate, emporium mall.
(b) Into an empty tree insert: lahore zoo, data darbar, food street.
Draw the tree after each rotation and name the case.

**Answer.**
(a) After *data darbar*: anarkali has balance −2 and its right child leans right → **RR case**,
`rotateLeft(anarkali)` → root **badshahi** (left anarkali, right data darbar).
*delhi gate* goes right of data darbar (balance of badshahi −1, fine). *emporium mall* goes right of
delhi gate → data darbar has balance −2 → **RR case**, `rotateLeft(data darbar)`:
```
          badshahi
         /        \
   anarkali     delhi gate
               /          \
        data darbar   emporium mall
```
(b) *food street* < lahore zoo → left; > data darbar → right of data darbar. lahore zoo has balance
+2 and its left child leans right → **LR case**: `rotateLeft(data darbar)` then `rotateRight(lahore zoo)`
→ root **food street** with left data darbar and right lahore zoo.

---

## Exercise 11 – Binary vs linear search (`binarySearchFirstGreater`)
Shortest distances from Lahore Fort, sorted (index: km):
0: 0.1, 1: 1.3, 2: 3.3, 3: 5.0, 4: 5.0, 5: 5.7, 6: 6.2, 7: 6.7, 8: 6.7, 9: 7.1, 10: 8.1, 11: 11.7,
12: 11.8, 13: 12.5, 14: 14.0, 15: 14.3, 16: 15.9, 17: 19.2, 18: 19.7.
Find the first place farther than **5.0 km** with binary search. Count the comparisons.

**Answer.**
| low | high | mid | key[mid] > 5.0 ? | action |
|---|---|---|---|---|
| 0 | 19 | 9 | 7.1 yes | high = 9 |
| 0 | 9 | 4 | 5.0 no | low = 5 |
| 5 | 9 | 7 | 6.7 yes | high = 7 |
| 5 | 7 | 6 | 6.2 yes | high = 6 |
| 5 | 6 | 5 | 5.7 yes | high = 5 |

low = high = **5** → 5 places are within 5.0 km and index 5 (Lahore Museum, 5.7 km) is the first
farther one. Binary search: 5 comparisons; linear search: 6 comparisons (indices 0–5). With 19 items
the difference is small; with 5,000 items it would be about 13 vs up to 5,000.
