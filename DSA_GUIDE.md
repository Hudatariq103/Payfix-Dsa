# PayFix - simple DSA viva guide

The website and every existing feature remain. Study `src/payfix.hpp` first. `src/support.hpp` handles ordinary input checking, currency, time and JSON escaping; `src/payfix_web.hpp` formats output for the browser and loads the sample data; `src/main.cpp` is the HTTP connection. The last three files are supporting infrastructure, not additional DSA algorithms.

## Operations: what to explain

| Operation | Main concepts | Simple explanation |
|---|---|---|
| Login/logout | None | JavaScript compares the demo credentials and remembers the session. |
| Register | Linked list + queue | Create one complaint, append it to the list, enqueue its pointer in the selected queue. |
| View all | Linked list | Start at head and follow next until null. |
| Search complaint ID | BST | Compare with current node, move left or right until found. |
| Search transaction ID | Hash table | Compute a bucket and compare the keys in that chain. |
| Process next | Queue + stack | Dequeue urgent first, otherwise routine; push old status and set Under Review. |
| Approve/reject | Stack | Locate record by its sequential ID in an ordinary pointer array; push old status and set result. |
| Undo | Stack (and queue if needed) | Pop last status, restore note and time; if Registered, restore the case to its original queue position. |
| Reports / CSV | Insertion sort | Collect pointers from the list, insertion-sort by amount; JavaScript exports the ordered records. |
| Dashboard | Linked list + queues | Read records and queue sizes; JS draws graphs. |

## Six concepts

1. **Singly linked list**: Each Complaint has a `next` pointer. `ComplaintList::append` adds at the tail; the master list owns the records. `records[id - 1001]` is a simple fixed pointer array for direct updates, not a search algorithm.
2. **Queue**: `IdQueue::enqueue` adds at the rear, `dequeue` removes the front. Two independent FIFO queues give urgent cases priority. The queue contains complaint pointers, so processing does not search the BST again. Undo uses `restore` to return a registered complaint to its original arrival order.
3. **Stack**: `StatusStack` is a two-element array, with `top = -1` at first. Push increments top, pop returns the top item and decrements top. There can only be two forward status transitions, Registered -> Under Review -> Resolved/Rejected. Undo pops one and allows it to be performed again. Previous note and timestamp are also restored. The ordinary activity log is stored separately in a vector for display, not used as the assessed stack.
4. **BST**: `insertTree` recursively inserts a pointer to an existing complaint; `ComplaintBST::search` visits the root and chooses the left or right child. `syncTree` inserts any new records not yet indexed when search or the website's tree snapshot is requested. The 12 demo records are inserted in mixed order so the initial tree is readable. Later sequential IDs may skew it. In-order traversal (left, root, right) lists sorted IDs.
5. **Hashing**: `TransactionHash::hash` computes `h = (h * 31 + character) % 101` for uppercase transaction references. A bucket is a linked chain. `lookup` checks each key in the selected chain; equal references can have multiple complaints. `syncHash` only adds new records when hash lookup is requested. Hashing is a minor search feature, not password security.
6. **Insertion sort**: `collect` copies pointers (not the complaints) from the linked list to an array. `insertionPass` takes the key and shifts smaller amounts to the right. Equal amounts keep their original order. The website animates the same C++ passes, not a separate JS sort.

## Complexity (algorithm work, excluding HTTP, formatting and audit logging)

| Operation | Time |
|---|---|
| Linked-list append | O(1) |
| List traversal | O(n) |
| Registration | O(1) after validation, before deferred index updates |
| Queue enqueue/dequeue; process next | O(1) |
| Resolution | O(1) for array lookup and stack push |
| Undo | O(1), or O(q) when reinserting into a waiting queue of q cases |
| BST search / insertion | O(h), worst O(n); deferred insertion of unindexed cases adds its own cost |
| Hash lookup | O(L + k) for bounded-length key comparisons, L is key length and k is bucket chain length; first lookup after additions also indexes those records |
| Insertion sort | O(n) best, O(n^2) average/worst |

There are still at most 500 complaints and the animation limit is 50. The array stack has only two snapshots because the allowed workflow has only two forward transitions. Audit storage can grow with actions. The full state response includes a tree snapshot, so refreshing the UI after registration may trigger deferred BST insertions. Do not claim the complete browser request is O(1).

## Viva demonstration

1. Login with `demo` / `payfix`. Register one routine and one urgent complaint. Show the list and queues.
2. Use Process next to show urgent-first FIFO. Open the complaint and approve or reject it with a note.
3. Click Undo twice to show stack pop and queue restoration. The activity log remains.
4. Search a complaint ID and explain the actual highlighted BST path.
5. Search `TXN-5248` in the small transaction lookup section; explain the hash bucket and chaining.
6. Open Reports, then the insertion-sort animation and explain one key and shift. Export CSV if requested.

The login is a shared educational demo, not separate customer/admin accounts. All data is in memory; no real banking or refunds occur. The design is unchanged.
