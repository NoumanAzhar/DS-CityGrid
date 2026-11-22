# DS-CityGrid
A C++ emergency dispatch and operations system built with custom AVL tree, BST, HashMap and MaxHeap data structures.

Nouman Azhar 
25L_3036

## Build command

For g++:

```
g++ -std=c++17 -Wall -ICore -IIndex -IEngine Engine/*.cpp -o citygrid
```

For MSVC:

```
cl /EHsc /std:c++17 /ICore /IIndex /IEngine Engine\*.cpp /Fe:citygrid.exe
```

Run:

```
citygrid <junctions file> <incidents file> <script file>
```

## Project structure

```
Core/      Junction.h, Incident.h (record structs and the priority comparator)
Index/     AVL.h, BST.h, HashMap.h, MaxHeap.h (templates)
Engine/    CityGrid.h, CityGrid.cpp, main.cpp
Tests/     T0_WorkedExample ... T9_Command_errors
README.md
```

## Class responsibilities

| Class | Responsibility |
|---|---|
| `AVL<K,V>` | Junction directory. `add` updates heights and rebalances (LL, RR, LR, RL) on the way back up. Also `find`, `printInOrder` and `printPreOrder`. Traversals call a function given by the engine, so the tree never prints. |
| `BST<K,V>` | Incident registry (V is `Incident*`). Unbalanced insert, three-case delete (leaf, one child, two children using the in-order successor), in-order and pre-order traversal. It owns the `Incident` objects and frees them. |
| `HashMap<K,V>` | Incident lookup by ID. Insert, find, remove and resize. Stores the same `Incident*` pointers and never deletes them. |
| `MaxHeap<T>` | Emergency priority desk (T is `Incident*`). Insert, peek, extract-max, remove-by-ID and size. |
| `CityGrid` | Reads and validates the files, parses and runs commands, prints all output, and keeps the four structures synchronized. |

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

The BST becomes O(n) (it degrades into a linked list) when incidents are inserted in sorted ID order, for example 1, 2, 3, 4, ...

## Tests

Each test folder contains `junctions.txt`, `incidents.txt`, `script.txt` and `expected_output.txt`.

| Folder | Edge cases covered |
|---|---|
| `T0_WorkedExample` | The Section 10 worked example from the manual |
| `T1_Avl_ll_rr` | Empty tree list and preorder, ascending inserts, LL and RR rotations, duplicate and missing junction |
| `T2_Avl_lr_rl` | LR and RL rotations, sorted listing |
| `T3_Bst_delete` | Delete a leaf, a node with one child, a node with two children (successor), the root and the last remaining incident; INC_LIST and INC_PREORDER on an empty tree |
| `T4_Bst_report_errors` | INC_REPORT validation errors, duplicate ID, missing junction, wrong argument count |
| `T5_Hash_collide_resize` | Colliding IDs 101 and 112, lookup after deleting a colliding ID, re-reporting a closed ID, resize 11 -> 23 |
| `T6_Heap_ties` | Ties on severity, ties on severity and timestamp, PRIORITY_NEXT and PRIORITY_SERVE on an empty heap |
| `T7_Heap_close_pending` | INC_CLOSE on a PENDING incident that is not at the top, REQUEST and INC_CLOSE on a missing ID |
| `T8_File_validation` | Every file rejection reason, blank lines, Windows line endings, comment lines, 10-digit ID |
| `T9_Command_errors` | Unknown command, wrong argument count, each invalid-field reason, duplicate REQUEST, continuing after errors |

