#pragma once
#include "payfix.hpp"

// Website-only adapter: validation, JSON responses, animation data and demo seed.
// No additional business rules or algorithms are hidden here.
namespace pf {
inline string AuditTrail::json() const {
    string r = "[";
    for (const auto& e : events) {
        if (r.size() > 1) r += ",";
        r += "{\"action\":" + quote(e.action) + ",\"at\":" + quote(e.at) + "}";
    }
    return r + "]";
}
inline string historyJson(const StatusStack& stack) {
    string r = "[";
    for (int i = stack.top; i >= 0; i--) {
        if (i != stack.top) r += ",";
        const auto& s = stack.items[i];
        r += "{\"status\":" + quote(s.status) + ",\"note\":" + quote(s.note) + ",\"at\":" + quote(s.changed) + "}";
    }
    return r + "]";
}
inline string complaintJson(const Complaint* c) {
    return "{\"id\":" + std::to_string(c->id) + ",\"customer\":" + quote(c->customer)
        + ",\"txnId\":" + quote(c->txnId) + ",\"amountPaisa\":" + std::to_string(c->amount)
        + ",\"issue\":" + quote(c->issue) + ",\"urgent\":" + (c->urgent ? "true" : "false")
        + ",\"status\":" + quote(c->status) + ",\"note\":" + quote(c->note)
        + ",\"created\":" + quote(c->created) + ",\"changed\":" + quote(c->changed)
        + ",\"history\":" + historyJson(c->history) + ",\"audit\":" + c->audit.json() + "}";
}
inline string queueJson(const IdQueue& q) {
    string r = "[";
    for (auto* n = q.front; n; n = n->next) {
        if (n != q.front) r += ",";
        r += std::to_string(n->complaint->id);
    }
    return r + "]";
}
inline string nodeId(TreeNode* node) { return node ? std::to_string(node->complaint->id) : "null"; }
inline void treeJson(TreeNode* n, string& r) {
    if (!n) return;
    if (r.size() > 1) r += ",";
    r += "{\"id\":" + nodeId(n) + ",\"left\":" + nodeId(n->left) + ",\"right\":" + nodeId(n->right) + "}";
    treeJson(n->left, r); treeJson(n->right, r);
}
inline void inOrder(TreeNode* n, string& r) {
    if (!n) return;
    inOrder(n->left, r);
    if (r.size() > 1) r += ",";
    r += nodeId(n);
    inOrder(n->right, r);
}
inline string arrayJson(Complaint* arr[], int n) {
    string r = "[";
    for (int i = 0; i < n; i++) { if (i) r += ","; r += std::to_string(arr[i]->id); }
    return r + "]";
}
class PayFixSystem : public PayFixCore {
public:
    explicit PayFixSystem(bool seed = true) { if (seed) seedDemo(); }
    int registerComplaint(string customer, string txn, string amount, string issue, bool urgent) {
        customer = trim(customer);
        if (customer.empty() || customer.size() > 80) throw std::runtime_error("Enter a customer name (1-80 characters).");
        for (unsigned char c : customer)
            if (!(std::isalpha(c) || c == ' ' || c == '-' || c == '\''))
                throw std::runtime_error("Customer name may contain letters, spaces, hyphens and apostrophes.");
        txn = normalizeTxn(txn);
        long long value = parseAmount(amount);
        if (!validIssue(issue)) throw std::runtime_error("Select a valid issue type.");
        return registerCase(customer, txn, value, issue, urgent);
    }
    void resolve(int id, string outcome, string note) {
        note = trim(note);
        if (note.empty() || note.size() > 500) throw std::runtime_error("Enter a resolution note (1-500 characters).");
        resolveCase(id, outcome, note);
    }
    Complaint* search(int id) { int path[capacity], steps; return searchCase(id, path, steps); }
    string searchJson(int id) {
        int path[capacity], steps;
        Complaint* c = searchCase(id, path, steps);
        string p = "[";
        for (int i = 0; i < steps; i++) { if (i) p += ","; p += std::to_string(path[i]); }
        return "{\"found\":" + string(c ? "true" : "false") + ",\"path\":" + p + "],\"comparisons\":"
            + std::to_string(steps) + ",\"complaint\":" + (c ? complaintJson(c) : "null") + "}";
    }
    string transactionJson(string txn) {
        txn = normalizeTxn(txn);
        Complaint* matches[capacity]; Complaint* checked[capacity]; int comparisons;
        int found = lookupTransaction(txn, matches, checked, comparisons);
        string chain = "[", results = "[";
        for (int i = 0; i < comparisons; i++) {
            if (i) chain += ",";
            Complaint* c = checked[i];
            chain += "{\"id\":" + std::to_string(c->id) + ",\"txnId\":" + quote(c->txnId)
                + ",\"match\":" + (c->txnId == txn ? "true" : "false") + "}";
        }
        for (int i = 0; i < found; i++) { if (i) results += ","; results += complaintJson(matches[i]); }
        return "{\"key\":" + quote(txn) + ",\"bucket\":" + std::to_string(TransactionHash::hash(txn))
            + ",\"bucketCount\":" + std::to_string(bucketCount) + ",\"comparisons\":" + std::to_string(comparisons)
            + ",\"chain\":" + chain + "],\"matches\":" + results + "]}";
    }
    string state() {
        string complaints = "[", nodes = "[", ordered = "[";
        for (Complaint* c = list.head; c; c = c->next) {
            if (c != list.head) complaints += ",";
            complaints += complaintJson(c);
        }
        syncTree(); // the browser asks for the tree visualization in this response
        treeJson(tree.root, nodes); inOrder(tree.root, ordered);
        return "{\"complaints\":" + complaints + "],\"urgentQueue\":" + queueJson(urgentQ)
            + ",\"routineQueue\":" + queueJson(normalQ) + ",\"tree\":" + nodes + "],\"inOrder\":" + ordered
            + "],\"nextId\":" + std::to_string(1001 + list.count) + "}";
    }
    string report(bool trace = false) const {
        Complaint* arr[capacity]; int n = collect(arr);
        if (trace && n > 50) throw std::runtime_error("Step-by-step sorting is limited to 50 cases. The full report still works.");
        int comparisons = 0, shifts = 0;
        string frames = trace ? "[{\"pass\":0,\"key\":null,\"order\":" + arrayJson(arr,n) + ",\"comparisons\":0,\"shifts\":0}" : "[";
        for (int i = 1; i < n; i++) {
            int key = arr[i]->id;
            insertionPass(arr,i,comparisons,shifts);
            if (trace) frames += ",{\"pass\":" + std::to_string(i) + ",\"key\":" + std::to_string(key)
                + ",\"order\":" + arrayJson(arr,n) + ",\"comparisons\":" + std::to_string(comparisons) + ",\"shifts\":" + std::to_string(shifts) + "}";
        }
        return "{\"order\":" + arrayJson(arr,n) + ",\"comparisons\":" + std::to_string(comparisons)
            + ",\"shifts\":" + std::to_string(shifts) + ",\"frames\":" + frames + "]}";
    }
private:
    void seedDemo() {
        const char* names[]={"Ayesha Khan","Taha Ali","Hadia Aziz","Usman Malik","Mariam Ahmed","Bilal Khan","Sara Noor","Hamza Shah","Zainab Ali","Ali Raza","Fatima Noor","Omar Farooq"};
        long long amounts[]={500000,850000,240000,1200000,1750000,680000,320000,2500000,960000,425000,1500000,850000};
        int issues[]={0,2,1,3,0,4,1,2,3,4,0,2};
        bool urgent[]={false,true,false,false,true,false,false,true,false,false,true,true};
        int days[]={6,6,5,4,4,4,3,2,2,1,1,0};
        for(int i=0;i<12;i++) {
            Complaint* c = addRecord(names[i],"TXN-"+std::to_string(5241+i),amounts[i],issueTypes[issues[i]],urgent[i],now(days[i]));
            if(i<6) {
                change(c,"Under Review","",now(days[i]-1));
                if(i==0||i==1||i==3) change(c,"Resolved","Simulated refund approved.",now(days[i]-2));
                if(i==2) change(c,"Rejected","Sample dispute was not eligible.",now(days[i]-2));
            } else queueFor(c).enqueue(c);
        }
        const int order[]={5,2,8,1,4,7,10,0,3,6,9,11};
        for(int i:order) tree.insert(list.records[i]);
    }
};
} // namespace pf
