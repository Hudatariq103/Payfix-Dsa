# PayFix — DSA implementation and viva guide

## 1. Design and actual code

The five concepts in the original proposal remain the basis of the application. The browser is only a GUI. C++ owns every complaint and performs the assessed operations.

### Singly linked list (`ComplaintList`)

A `Node` stores a pointer to a `Complaint` and a pointer to the next node. `head_` starts traversal; `tail_` makes appending O(1). The list owns each complaint and deletes it on destruction. `json()` traverses the list in registration order. The All Complaints page and Linked List visualizer display this returned order.

### Two ordinary FIFO queues (`IdQueue`)

A manually linked queue maintains `front_`, `rear_`, and `count_`. `enqueue()` inserts at the rear; `dequeue()` removes the front and frees its node. `PayFixSystem::processNext()` chooses the urgent queue if nonempty; otherwise it chooses the routine queue. It searches the complaint ID in the BST, pushes its previous status, changes it to Under Review and removes its ID from the queue.

This is **not a heap priority queue**. The design implements urgency using two ordinary FIFO queues, in accordance with the original proposal's syllabus restriction. When undo restores a Registered case, `restore()` inserts its ID at the correct original registration position (O(q), where q is queue length). This avoids duplicate IDs and FIFO violations.

### Binary search tree (`ComplaintBST`)

Each tree node stores the complaint ID, a non-owning pointer to the complaint, and pointers to left and right children. Smaller IDs go left and larger IDs go right. `search()` compares one node at a time. It can emit the actual visited path and comparison count. `ordered()` is recursive in-order traversal. The visualizer receives the exact tree shape from C++.

The initial twelve records are registered in chronological order, then their BST index is inserted in mixed order to provide an informative demo tree. New records receive sequential IDs. The tree is not balanced, so search may degrade to O(n) as it becomes skewed. This limitation is displayed in the UI.

### Status stack (`StatusStack`)

A complaint owns a linked stack. Each snapshot contains the previous status, resolution note and status timestamp. `push()` links a new node to the top. `pop()` removes the top and returns the snapshot. Undo restores this previous state and frees the popped node. A second linked list, `AuditTrail`, preserves the recorded events including Undo actions; it is deliberately separate from the reversible stack.

### Insertion sort (`PayFixSystem::report`)

The controller copies complaint pointers from the linked list into a temporary dynamically allocated C-style array. For every index i from 1 to n-1, it saves a key, shifts smaller amounts to the right, then inserts the key at its correct position. The comparison is strictly less than the key to preserve the order of equal amounts. `report(true)` captures actual snapshots after each complete insertion pass, cumulative comparisons and shifts. JavaScript animates those snapshots; it does not sort the complaint amounts itself. The underlying list is unchanged.

## 2. Complexity (n = complaints, h = BST height, q = queue length)

| Operation | Time | Notes |
|---|---|---|
| Linked list append | O(1) | Tail pointer |
| Linked list traversal | O(n) | Visits every node |
| Queue enqueue / dequeue | O(1) | Front and rear pointers |
| BST search / insert | O(h) | Typical reasonably balanced O(log n), worst O(n) |
| Registration | O(h) | List append + BST insert + queue enqueue |
| Process next case | O(h) | Queue choice/dequeue O(1), BST lookup O(h) |
| Status push / pop | O(1) | After finding the complaint |
| Resolution | O(h) | BST lookup + stack push |
| Undo | O(h) normally; O(h + q) if restored to Registered | Correct FIFO reinsertion |
| In-order tree listing | O(n) | Recursive traversal |
| Insertion sort | Best O(n), average/worst O(n^2) | Temporary pointer array O(n) |
| Sort trace | O(n^2) output space | One complete array per pass, capped at 50 cases |

Memory is O(n + e), where e includes recorded audit events and status snapshots; a report temporarily uses O(n) extra pointer storage. Recursive BST traversal/destruction uses O(h) call stack. The browser receives full snapshots, so HTTP serialization and rendering add traversal/output costs beyond the core DSA operation itself. All node owners delete their nodes; BST nodes hold non-owning complaint pointers. Copying owner classes is disabled to prevent accidental double deletion.

## 3. API map

| HTTP | Path | Purpose |
|---|---|---|
| GET | `/api/state` | List traversal, tree shape, queues, stack and audit contents |
| GET | `/api/search?id=PF-1005` | BST lookup with comparison path |
| GET | `/api/report` | Stable sorted ID array, comparisons and shifts |
| GET | `/api/report?trace=1` | Insertion sort frames |
| POST | `/api/register` | customer, txnId, amount, issue, urgency |
| POST | `/api/process` | Process next queued case |
| POST | `/api/resolve` | id, outcome, note |
| POST | `/api/undo` | id |
| POST | `/api/reset` | Restore fictional sample dataset |

POST uses `application/x-www-form-urlencoded` and `X-PayFix-Request: 1`. Responses are JSON. The local server serves only explicit known static files; it validates localhost Host and rejects cross-origin mutation requests. These are demo safeguards, not production security or real authentication.

## 4. Recommended viva demonstration (5–7 minutes)

1. Start the server and enter the demo account. Explain the dashboard's counts and graphs are calculated from the actual data.
2. Open Register Complaint. Register an urgent ATM failure and a routine duplicate charge using fictional customer names. Show the generated IDs.
3. Open DSA Visualizer > Linked list to see the new tail nodes, then FIFO queues to see the IDs in their assigned queue. Select Process next: the urgent front is served first, including existing sample cases.
4. Use Search Complaint, for example `PF-1008`. Show the actual BST path and comparison count. Search `PF-9999` to demonstrate a miss.
5. Open an Under Review case, approve the simulated refund with a note, inspect the history stack, then Undo. Show the status restored, and the Undo event retained in the audit log. Undo again if appropriate to restore it to its queue.
6. Open Reports, explain stable descending insertion sort, and use the DSA Visualizer's Insertion sort tab. Click Next pass and Play to demonstrate the sorted prefix and cumulative comparison/shift counters.
7. End by explaining the unbalanced BST worst case, in-memory storage, and no real transactions.

## 5. Key viva questions

- Why both a list and BST? The list owns records and preserves registration order; the BST indexes the same records by ID without duplicating them.
- Why two FIFO queues instead of a priority heap? The syllabus scope allows ordinary FIFO queues; urgency is binary, so two queues implement urgent-first selection in O(1).
- How does Undo work? It pops a previous snapshot, restores status/note/time, and restores FIFO placement only when Registered is restored.
- Is BST lookup always O(log n)? No. Height determines lookup cost; a skewed tree is O(n).
- Why insertion sort? It is a simple stable course algorithm suitable for small datasets, and its passes are easy to visualize.
- Are JavaScript charts the DSA implementation? No. The C++ backend performs the assessed operations; the GUI draws the results.
- Is PayFix a real banking application? No. It is a localhost educational simulation with fictional records.
