#pragma once
#include "support.hpp"

// Core DSA and complaint operations. Read this file for the viva.
// The website adapter is in payfix_web.hpp; HTTP is in main.cpp.
namespace pf {
const int capacity = 500;
struct Snapshot { string status, note, changed; };

// 1. Array stack: a complaint has at most two forward status changes.
struct StatusStack {
    Snapshot items[2];
    int top = -1;
    bool empty() const { return top == -1; }
    int size() const { return top + 1; }
    void push(Snapshot value) {
        if (top == 1) throw std::runtime_error("Status stack is full.");
        items[++top] = value;
    }
    Snapshot pop() {
        if (empty()) throw std::runtime_error("Status stack is empty.");
        return items[top--];
    }
};
struct AuditEvent { string action, at; };
// Ordinary activity display, not a course data structure.
struct AuditTrail {
    std::vector<AuditEvent> events;
    void append(string action, string at) { events.push_back({action, at}); }
    string json() const; // formatting only, implemented in payfix_web.hpp
};
struct Complaint {
    int id;
    string customer, txnId;
    long long amount; // paisa (100 paisa = 1 PKR)
    string issue;
    bool urgent;
    string status = "Registered", note, created, changed;
    StatusStack history;
    AuditTrail audit;
    Complaint* next = nullptr;
};

// 2. Linked list: the master record collection.
struct ComplaintList {
    Complaint* head = nullptr;
    Complaint* tail = nullptr;
    // An ordinary array of pointers provides direct access by sequential ID.
    Complaint* records[capacity] = {};
    int count = 0;
    ~ComplaintList() {
        while (head) {
            Complaint* old = head;
            head = head->next;
            delete old;
        }
    }
    void append(Complaint* c) {
        if (tail) tail->next = c;
        else head = c;
        tail = c;
        records[count++] = c;
    }
    Complaint* find(int id) const {
        int i = id - 1001;
        if (i < 0 || i >= count) return nullptr;
        return records[i];
    }
};

// 3. FIFO queue: holds pointers to existing complaints, not copies.
struct QueueNode { Complaint* complaint; QueueNode* next; };
struct IdQueue {
    QueueNode* front = nullptr;
    QueueNode* rear = nullptr;
    bool empty() const { return front == nullptr; }
    ~IdQueue() { while (!empty()) dequeue(); }
    void enqueue(Complaint* c) {
        QueueNode* node = new QueueNode{c, nullptr};
        if (rear) rear->next = node;
        else front = node;
        rear = node;
    }
    Complaint* dequeue() {
        if (empty()) return nullptr;
        QueueNode* old = front;
        Complaint* c = old->complaint;
        front = old->next;
        if (!front) rear = nullptr;
        delete old;
        return c;
    }
    // Only used for undo: put the case back in original registration order.
    void restore(Complaint* c) {
        QueueNode* previous = nullptr;
        QueueNode* current = front;
        while (current && current->complaint->id < c->id) {
            previous = current;
            current = current->next;
        }
        QueueNode* node = new QueueNode{c, current};
        if (previous) previous->next = node;
        else front = node;
        if (!current) rear = node;
    }
};

// 4. BST: used only for search and the tree visualization.
struct TreeNode {
    Complaint* complaint;
    TreeNode* left = nullptr;
    TreeNode* right = nullptr;
    explicit TreeNode(Complaint* c) : complaint(c) {}
};
inline TreeNode* insertTree(TreeNode* root, Complaint* c) {
    if (!root) return new TreeNode(c);
    if (c->id < root->complaint->id) root->left = insertTree(root->left, c);
    else root->right = insertTree(root->right, c);
    return root;
}
inline void deleteTree(TreeNode* root) {
    if (!root) return;
    deleteTree(root->left);
    deleteTree(root->right);
    delete root;
}
struct ComplaintBST {
    TreeNode* root = nullptr;
    int indexed = 0;
    ~ComplaintBST() { deleteTree(root); }
    void insert(Complaint* c) { root = insertTree(root, c); ++indexed; }
    Complaint* search(int id, int path[], int& steps) const {
        TreeNode* current = root;
        steps = 0;
        while (current) {
            int key = current->complaint->id;
            path[steps++] = key;
            if (id == key) return current->complaint;
            if (id < key) current = current->left;
            else current = current->right;
        }
        return nullptr;
    }
};

// 5. Small hash table: transaction lookup only, with separate chaining.
const int bucketCount = 101;
struct HashNode { Complaint* complaint; HashNode* next; };
struct TransactionHash {
    HashNode* buckets[bucketCount] = {};
    int indexed = 0;
    ~TransactionHash() {
        for (int i = 0; i < bucketCount; i++) {
            while (buckets[i]) {
                HashNode* old = buckets[i];
                buckets[i] = old->next;
                delete old;
            }
        }
    }
    static int hash(const string& key) {
        int h = 0;
        for (unsigned char ch : key) h = (h * 31 + ch) % bucketCount;
        return h;
    }
    void insert(Complaint* c) {
        int b = hash(c->txnId);
        buckets[b] = new HashNode{c, buckets[b]};
        ++indexed;
    }
    int lookup(const string& key, Complaint* matches[], Complaint* checked[], int& comparisons) const {
        int found = 0;
        comparisons = 0;
        int b = hash(key);
        for (HashNode* node = buckets[b]; node; node = node->next) {
            Complaint* c = node->complaint;
            checked[comparisons++] = c;
            if (c->txnId == key) matches[found++] = c;
        }
        return found;
    }
};

class PayFixCore {
protected:
    ComplaintList list;
    IdQueue urgentQ, normalQ;
    ComplaintBST tree;
    TransactionHash hashTable;
    // Only lookup/visualization needs these secondary indexes.
    // New records are appended to each index when it is next requested.
    void syncTree() {
        while (tree.indexed < list.count) tree.insert(list.records[tree.indexed]);
    }
    void syncHash() {
        while (hashTable.indexed < list.count) hashTable.insert(list.records[hashTable.indexed]);
    }
    IdQueue& queueFor(Complaint* c) {
        if (c->urgent) return urgentQ;
        return normalQ;
    }
    Complaint* require(int id) {
        Complaint* c = list.find(id);
        if (!c) throw std::runtime_error("Complaint not found.");
        return c;
    }
    void change(Complaint* c, string status, string note, string at) {
        c->history.push({c->status, c->note, c->changed});
        c->status = status;
        c->note = note;
        c->changed = at;
        c->audit.append("Status changed to " + status, at);
    }
    // Record construction / simple metadata. Validation is outside this file.
    Complaint* addRecord(string customer, string txn, long long amount,
                         string issue, bool urgent, string at) {
        Complaint* c = new Complaint;
        c->id = 1001 + list.count;
        c->customer = customer;
        c->txnId = txn;
        c->amount = amount;
        c->issue = issue;
        c->urgent = urgent;
        c->created = c->changed = at;
        c->audit.append("Complaint registered", at);
        list.append(c);
        return c;
    }
public:
    PayFixCore() = default;
    PayFixCore(const PayFixCore&) = delete;
    PayFixCore& operator=(const PayFixCore&) = delete;
    // Registration: linked list + FIFO queue.
    int registerCase(string customer, string txn, long long amount, string issue, bool urgent) {
        if (list.count == capacity) throw std::runtime_error("Demo limit of 500 complaints reached.");
        Complaint* c = addRecord(customer, txn, amount, issue, urgent, now());
        queueFor(c).enqueue(c);
        return c->id;
    }
    // Processing: queue + status stack. No BST lookup is needed.
    int processNext() {
        Complaint* c;
        if (!urgentQ.empty()) c = urgentQ.dequeue();
        else c = normalQ.dequeue();
        if (!c) throw std::runtime_error("No complaints waiting to be processed.");
        change(c, "Under Review", "", now());
        return c->id;
    }
    // Resolution: stack only (direct array access locates the record).
    void resolveCase(int id, string outcome, string note) {
        Complaint* c = require(id);
        if (c->status != "Under Review")
            throw std::runtime_error("Only a complaint under review can be resolved or rejected.");
        if (outcome != "Resolved" && outcome != "Rejected")
            throw std::runtime_error("Choose Resolved or Rejected.");
        change(c, outcome, note, now());
    }
    // Undo: stack + queue, only if returning to Registered.
    void undo(int id) {
        Complaint* c = require(id);
        if (c->history.empty()) throw std::runtime_error("No previous status to restore.");
        string before = c->status;
        Snapshot previous = c->history.pop();
        c->status = previous.status;
        c->note = previous.note;
        c->changed = previous.changed;
        if (c->status == "Registered") queueFor(c).restore(c);
        c->audit.append("Undo: " + before + " to " + c->status, now());
    }
    Complaint* searchCase(int id, int path[], int& steps) {
        syncTree();
        return tree.search(id, path, steps);
    }
    int lookupTransaction(const string& key, Complaint* matches[], Complaint* checked[], int& comparisons) {
        syncHash();
        return hashTable.lookup(key, matches, checked, comparisons);
    }
    // 6. Insertion sort: a temporary array of pointers, highest amount first.
    int collect(Complaint* arr[]) const {
        int n = 0;
        for (Complaint* c = list.head; c; c = c->next) arr[n++] = c;
        return n;
    }
    // One ordinary insertion-sort pass. The visualizer calls this same function.
    void insertionPass(Complaint* arr[], int i, int& comparisons, int& shifts) const {
        Complaint* key = arr[i];
        int j = i - 1;
        while (j >= 0) {
            ++comparisons;
            if (arr[j]->amount >= key->amount) break;
            arr[j + 1] = arr[j];
            ++shifts;
            --j;
        }
        arr[j + 1] = key;
    }
};
} // namespace pf
