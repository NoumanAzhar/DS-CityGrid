# DS-CityGrid
A C++ emergency dispatch and operations system built with custom AVL tree, BST, HashMap, MaxHeap and graph data structures. It keeps a junction directory, an incident registry and an emergency priority desk, models the city's roads as an undirected graph (adjacency lists with BFS and DFS), and dispatches the nearest suitable unit to the most urgent incident.

Nouman Azhar 
25L_3036

## Build command

For g++:

```
g++ -std=c++17 -Wall -Icore -Iindex -Igraph -Iengine engine/*.cpp -o citygrid
```

For MSVC:

```
cl /EHsc /std:c++17 /Icore /Iindex /Igraph /Iengine engine\*.cpp /Fe:citygrid.exe
```

Run:

```
citygrid <junctions file> <incidents file> <roads file> <script file>
```

## Project structure

```
core/      Junction.h, Incident.h (record structs and the priority comparator, Junction now also stores its vertex index)
index/     AVL.h, BST.h, HashMap.h, MaxHeap.h (templates)
graph/     Graph.h, Queue.h, Stack.h
engine/    CityGrid.h, CityGrid.cpp, main.cpp
tests/     test01_roads_validation ... test16_road_removal_positions
README.md
```

## Class responsibilities

| Class | Responsibility |
|---|---|
| `AVL<K,V>` | Junction directory. `add` updates heights and rebalances (LL, RR, LR, RL) on the way back up. Also `find`, `printInOrder` and `printPreOrder`. Traversals call a function given by the engine, so the tree never prints. Also converts a junction ID to its vertex index (`find(id)->index`). |
| `BST<K,V>` | Incident registry (V is `Incident*`). Unbalanced insert, three-case delete (leaf, one child, two children using the in-order successor), in-order and pre-order traversal. It owns the `Incident` objects and frees them. |
| `HashMap<K,V>` | Incident lookup by ID. Insert, find, remove and resize. Stores the same `Incident*` pointers and never deletes them. |
| `MaxHeap<T>` | Emergency priority desk (T is `Incident*`). Insert, peek, extract-max, remove-by-ID and size. |
| `Queue<T>` | Own linked-list FIFO queue with O(1) enqueue and dequeue. Used by BFS. |
| `Stack<T>` | Own linked-list stack with O(1) push and pop. Used by the non-recursive DFS. |
| `Graph` | Vertex array `vertexId[]` (index to junction ID, capacity 16 and doubling), array of sorted singly linked adjacency lists, add and remove road, BFS (hops and parents), DFS, connected components and cycle detection. It never prints, it returns results to the engine. |
| `CityGrid` | Reads and validates the three files (junctions, incidents, roads), parses and runs commands, prints all output, and keeps the four structures and the graph synchronized. Also runs the road commands and `DISPATCH_NEXT`. |

## Collision method

The hash table uses **separate chaining**: each bucket is its own linked list, new entries are added at the head.

- **Hash function:** `index = key % capacity`, with an initial capacity of 11.
- **Deletion:** the node is unlinked from its chain and deleted.
- **Resizing:** load factor is active entries / capacity. Right after an insert makes it greater than 0.75, the capacity becomes the smallest prime >= 2 x the old capacity. Every node is re-linked using `key % new capacity`. The table never shrinks.

## Priority comparator

Incident A is above incident B when:
1. A has a higher severity, or
2. the severities are equal and A has the earlier (smaller) timestamp, or
3. both are equal and A has the smaller incident ID.

Because IDs are unique, the order is always fully determined.

## Record ownership

- `CityGrid::addIncident` allocates each `Incident` once with `new`.
- The **BST owns it**: it deletes the object when the incident is closed and when the BST is destroyed.
- The **hash table and heap** only store the same `Incident*` and never copy or delete it.
- **Closing** an incident removes it from the heap (if PENDING), then from the hash table, and only then from the BST, which deletes the object. No structure is left holding a dangling pointer.
- **DISPATCH_NEXT** only peeks at the top of the heap while it searches for a unit. When a unit is found it closes the incident exactly like `PRIORITY_SERVE`: heap, then hash table, then BST. When no unit is found nothing changes and the incident stays PENDING at the top.

## Road graph

- Every junction is also a vertex. The graph is an array of adjacency lists (no adjacency matrix). Each list is kept sorted by the neighbour's junction ID, ascending, at all times, so every traversal visits neighbours in ascending ID.
- A road A-B is stored twice, once in A's list and once in B's list, and counted once in `GRAPH_STATS`.
- `Graph` has no knowledge of junction names, types or incidents. `CityGrid` supplies the vertices in ascending ID order (one AVL inorder pass) when a command needs sorted output.

## Junction ID to vertex index and back

- A junction gets the next vertex index (0, 1, 2, ...) when it is accepted, from the junctions file or from `CITY_ADD`. `CityGrid::addJunction` calls `Graph::addVertex(id)` and stores the returned index in the `Junction` record inside the AVL tree.
- ID to index: AVL `find(id)` then `->index`, O(log V).
- Index to ID: the array `Graph::vertexId[index]`, O(1).
- `CityGrid` also keeps an array `byIndex[]` of pointers to the `Junction` records (AVL nodes never move). It starts at capacity 16 and doubles, and gives the junction type of a vertex in O(1) for `NEAREST` and `DISPATCH_NEXT`.

## How DFS produces the required order

DFS is not recursive. It uses the own `Stack<Frame>`, where a frame holds a vertex, its parent and a pointer to the next neighbour still to examine. A vertex is output and marked visited when its frame is pushed. For the top frame, the next unvisited neighbour (the lists are sorted by ascending ID) is taken: the frame is pushed back with its pointer moved past that neighbour, then the neighbour's frame is pushed. This is exactly the order of the recursive `visit(u)` procedure, and it cannot overflow the call stack on a long path.

## How cycle detection works

`CYCLE` runs the same stack based DFS from every unvisited vertex, so every component is checked. While the neighbours of a vertex are examined, a neighbour that is already visited and is not the parent of the current vertex means a cycle exists. The tree edge to a child is already skipped when the frame resumes, so a tree is never reported as a cycle. Counting roads against junctions is not used.

## Time complexity

| Command | Complexity |
|---|---|
| CITY_ADD, CITY_FIND | O(log n) |
| CITY_LIST, CITY_PREORDER | O(n) |
| INC_REPORT | O(h + log n) + O(1) average |
| INC_FIND, REQUEST lookup | O(1) average |
| INC_LIST, INC_PREORDER | O(n) |
| INC_CLOSE | O(n) heap search + O(log n) + O(h) + O(1) average |
| REQUEST insert | O(log n) |
| PRIORITY_NEXT, PRIORITY_COUNT | O(1) |
| PRIORITY_SERVE | O(log n) + O(h) + O(1) average |
| HASH_STATS | O(1) |
| Hash resize | O(n), only when triggered |
| Roads file loading, ROAD_ADD | O(log V + deg(a) + deg(b)) per road |
| ROAD_REMOVE | O(log V + deg(a) + deg(b)) |
| ROAD_LIST | O(log V + deg(id)) |
| GRAPH_STATS | O(1) |
| BFS, DFS, ROUTE | O(V + E) |
| WITHIN, NEAREST | O(V + E) |
| COMPONENTS, CYCLE | O(V + E) |
| DISPATCH_NEXT | O(1) heap peek + one BFS O(V + E) + the Phase 1 cost of closing an incident |
| CITY_ADD (Phase 2) | O(log V) amortized, because the vertex array doubling is amortized |

V = number of junctions, E = number of roads, deg(x) = number of roads at junction x.

The BST becomes O(n) (it degrades into a linked list) when incidents are inserted in sorted ID order, for example 1, 2, 3, 4, ...

## Tests

Each test folder contains `junctions.txt`, `incidents.txt`, `roads.txt`, `script.txt` and `expected_output.txt`.

| Folder | Edge cases covered |
|---|---|
| `test01_roads_validation` | Every roads file rejection reason, spaces, blank lines and Windows line endings, duplicate road written in reverse, leading zeros |
| `test02_empty_roads` | Empty roads file, ROAD_LIST of a junction with no roads, BFS, DFS, NEAREST and WITHIN with no roads, all junctions isolated |
| `test03_road_commands` | Roads between CITY_ADD junctions, removal in reverse order, removing a road that does not exist, every road command diagnostic in order |
| `test04_vertex_growth` | 40 vertices (array doubling twice) from the file and CITY_ADD |
| `test05_bfs_dfs_differ` | BFS and DFS orders differ, start with no roads, BFS and DFS diagnostics |
| `test06_citadd_traversal` | Junctions created by CITY_ADD with no roads, then connected in a cycle where BFS and DFS differ |
| `test07_route_within` | Tie between two routes, a = b, unreachable, WITHIN with k = 0, k larger than any hops value and no reachable junctions, diagnostics order |
| `test08_nearest` | The start itself has the type, tie at the same hops (smallest ID wins even when found later), no reachable facility, invalid type, diagnostics order |
| `test09_components_forest` | Several components with isolated junctions, forest without a cycle, cycle only in a later component, cycle removed again |
| `test10_empty_graph_cycle` | No junctions (COMPONENTS 0, CYCLE NO), then a graph built only with CITY_ADD and ROAD_ADD |
| `test11_dispatch_basic` | Empty heap, incident at the facility junction (0 hops), NO UNIT then ROAD_ADD then dispatch, INC_FIND after dispatch |
| `test12_dispatch_consistency` | Priority order with ties, incident closed before dispatch, heap, hash table and BST stay consistent |
| `test13_worked_example` | The Section 12 worked example from the manual |
| `test14_phase1_regression` | All Assignment 4 commands and load errors with four arguments |
| `test15_input_formats` | IDs 000000001 and 999999999, tabs and blank lines in the roads file, missing final newline, 10-digit hop count rejected, more than 8 tokens, lower case command, remove then re-add a road |
| `test16_road_removal_positions` | Removing the first, middle and last neighbour of an adjacency list, then re-adding in sorted order |
