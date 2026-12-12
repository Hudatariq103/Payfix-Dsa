#pragma once
#include <string>
#include <stdexcept>
#include <sstream>
#include <iomanip>
#include <ctime>
#include <chrono>
#include <cctype>
#include <memory>
#include <initializer_list>

// All five course concepts are implemented manually. No STL data-structure
// containers are used for complaints, tree, queues, history or sorting.
namespace pf {
using std::string;
inline string quote(const string& s) {
    string r="\"";
    const char* hex="0123456789abcdef";
    for(unsigned char c:s) {
        if(c=='"'||c=='\\') {r+='\\'; r+=char(c);}
        else if(c<32) {r+="\\u00"; r+=hex[c>>4]; r+=hex[c&15];}
        else r+=char(c);
    }
    return r+'"';
}
inline string now(int daysAgo=0) {
    auto t=std::chrono::system_clock::to_time_t(std::chrono::system_clock::now()-std::chrono::hours(24*daysAgo));
    // The demo server is single-threaded; copy the standard UTC conversion.
    std::tm tm=*std::gmtime(&t);
    std::ostringstream out; out<<std::put_time(&tm,"%Y-%m-%dT%H:%M:%SZ"); return out.str();
}
inline string trim(string s) {
    auto a=s.find_first_not_of(" \t\r\n"); if(a==string::npos)return "";
    return s.substr(a,s.find_last_not_of(" \t\r\n")-a+1);
}
inline int parseId(string s) {
    s=trim(s); if(s.rfind("PF-",0)==0||s.rfind("pf-",0)==0)s=s.substr(3);
    if(s.empty()||s.size()>9) throw std::runtime_error("Enter a valid complaint ID, for example PF-1004.");
    int n=0; for(char c:s){if(c<'0'||c>'9')throw std::runtime_error("Enter a valid complaint ID."); n=n*10+c-'0';} return n;
}
// Money is stored in integer paisa; input admits at most two decimals.
inline long long parseAmount(string s) {
    s=trim(s); if(s.empty()||s.size()>13)throw std::runtime_error("Enter an amount from PKR 0.01 to 999,999,999.99.");
    long long whole=0, frac=0; int digits=0, decimals=0; bool dot=false;
    for(char c:s){if(c=='.'&&!dot){dot=true;continue;} if(c<'0'||c>'9')throw std::runtime_error("Enter a positive numeric amount (up to two decimal places)."); if(dot){if(++decimals>2)throw std::runtime_error("Use at most two decimal places."); frac=frac*10+c-'0';}else{++digits; whole=whole*10+c-'0'; if(whole>999999999)throw std::runtime_error("Amount exceeds the demo limit.");}}
    if(!digits || (dot&&!decimals))throw std::runtime_error("Enter a valid amount.");
    if(decimals==1)frac*=10;
    long long value=whole*100+frac; if(value<=0)throw std::runtime_error("Amount must be greater than zero."); return value;
}
inline const char* const issueTypes[]={"Debited, not credited","Duplicate charge","ATM cash not dispensed","Reversal not received","Wrong amount charged"};
inline bool validIssue(const string& s){for(auto t:issueTypes)if(s==t)return true;return false;}
inline string idLabel(int id){return "PF-"+std::to_string(id);}
struct Snapshot {string status,note,changed;};
// 1. LIFO linked stack: each complaint owns its status snapshots.
class StatusStack {
    struct Node {Snapshot value; Node* next;}; Node* top_=nullptr; int count_=0;
public:
    StatusStack()=default; StatusStack(const StatusStack&)=delete; StatusStack& operator=(const StatusStack&)=delete;
    ~StatusStack(){while(top_){Node* old=top_;top_=old->next;delete old;}}
    void push(const Snapshot& s){top_=new Node{s,top_};++count_;}
    Snapshot pop(){if(!top_)throw std::runtime_error("No previous status to restore."); Node* old=top_; Snapshot s=old->value;top_=old->next;delete old;--count_;return s;}
    bool empty()const{return !top_;} int size()const{return count_;}
    string json()const{string r="[";for(Node* n=top_;n;n=n->next){if(n!=top_)r+=",";r+="{\"status\":"+quote(n->value.status)+",\"note\":"+quote(n->value.note)+",\"at\":"+quote(n->value.changed)+"}";}return r+"]";}
};
// Append-only audit list retains events even after a stack pop.
class AuditTrail {
    struct Node {string action,at;Node* next;};Node* head_=nullptr;Node* tail_=nullptr;
public:
    AuditTrail()=default; AuditTrail(const AuditTrail&)=delete;AuditTrail& operator=(const AuditTrail&)=delete;
    ~AuditTrail(){while(head_){Node* n=head_;head_=n->next;delete n;}}
    void append(const string& a,const string& at){Node* n=new Node{a,at,nullptr};if(tail_)tail_->next=n;else head_=n;tail_=n;}
    string json()const{string r="[";for(Node* n=head_;n;n=n->next){if(n!=head_)r+=",";r+="{\"action\":"+quote(n->action)+",\"at\":"+quote(n->at)+"}";}return r+"]";}
};
struct Complaint {
    int id; string customer,txnId; long long amount; string issue; bool urgent;
    string status="Registered",note,created,changed; StatusStack history; AuditTrail audit;
    Complaint(int i,string c,string tx,long long a,string it,bool u,string at):id(i),customer(c),txnId(tx),amount(a),issue(it),urgent(u),created(at),changed(at){audit.append("Complaint registered",at);}
    string json()const{
        return "{\"id\":"+std::to_string(id)+",\"customer\":"+quote(customer)+",\"txnId\":"+quote(txnId)+",\"amountPaisa\":"+std::to_string(amount)+",\"issue\":"+quote(issue)+",\"urgent\":"+(urgent?"true":"false")+",\"status\":"+quote(status)+",\"note\":"+quote(note)+",\"created\":"+quote(created)+",\"changed\":"+quote(changed)+",\"history\":"+history.json()+",\"audit\":"+audit.json()+"}";
    }
};
// 2. Master singly linked list: owns all Complaint objects.
class ComplaintList {
public:
    struct Node {Complaint* value;Node* next;};
private:
    Node* head_=nullptr;Node* tail_=nullptr;int count_=0;
public:
    ComplaintList()=default;ComplaintList(const ComplaintList&)=delete;ComplaintList& operator=(const ComplaintList&)=delete;
    ~ComplaintList(){while(head_){Node* n=head_;head_=n->next;delete n->value;delete n;}}
    void append(Complaint* c){Node* n=new Node{c,nullptr};if(tail_)tail_->next=n;else head_=n;tail_=n;++count_;}
    Node* head()const{return head_;}int size()const{return count_;}
    string json()const{string r="[";for(Node* n=head_;n;n=n->next){if(n!=head_)r+=",";r+=n->value->json();}return r+"]";}
};
// 3. Ordinary FIFO linked queue; undo may restore original arrival order.
class IdQueue {
    struct Node {int id;Node* next;};Node* front_=nullptr;Node* rear_=nullptr;int count_=0;
public:
    IdQueue()=default;IdQueue(const IdQueue&)=delete;IdQueue& operator=(const IdQueue&)=delete;
    ~IdQueue(){while(front_)dequeue();}
    bool empty()const{return !front_;}int size()const{return count_;}int front()const{return front_?front_->id:-1;}
    void enqueue(int id){Node* n=new Node{id,nullptr};if(rear_)rear_->next=n;else front_=n;rear_=n;++count_;}
    int dequeue(){if(!front_)return -1;Node* old=front_;int id=old->id;front_=old->next;if(!front_)rear_=nullptr;delete old;--count_;return id;}
    // Exceptional undo only: sorted IDs correspond to original arrival order.
    // O(n), unlike regular O(1) enqueue/dequeue.
    void restore(int id){Node* prev=nullptr;Node* cur=front_;while(cur&&cur->id<id){prev=cur;cur=cur->next;}if(cur&&cur->id==id)throw std::logic_error("Duplicate queue entry");Node* n=new Node{id,cur};if(prev)prev->next=n;else front_=n;if(!cur)rear_=n;++count_;}
    string json()const{string r="[";for(Node* n=front_;n;n=n->next){if(n!=front_)r+=",";r+=std::to_string(n->id);}return r+"]";}
};
// 4. Unbalanced BST: nodes reference existing complaints, never duplicate them.
class ComplaintBST {
    struct Node {int id;Complaint* record;Node* left;Node* right;};Node* root_=nullptr;
    static void clear(Node* n){if(!n)return;clear(n->left);clear(n->right);delete n;}
    static void flatten(Node* n,string& s){if(!n)return;if(s.size()>1)s+=",";s+="{\"id\":"+std::to_string(n->id)+",\"left\":"+(n->left?std::to_string(n->left->id):"null")+",\"right\":"+(n->right?std::to_string(n->right->id):"null")+"}";flatten(n->left,s);flatten(n->right,s);}
    static void inOrder(Node* n,string& s){if(!n)return;inOrder(n->left,s);if(s.size()>1)s+=",";s+=std::to_string(n->id);inOrder(n->right,s);}
public:
    ComplaintBST()=default;ComplaintBST(const ComplaintBST&)=delete;ComplaintBST& operator=(const ComplaintBST&)=delete;
    ~ComplaintBST(){clear(root_);}
    void insert(Complaint* c){Node** link=&root_;while(*link){if(c->id==(*link)->id)throw std::logic_error("Duplicate complaint ID");link=c->id<(*link)->id?&(*link)->left:&(*link)->right;}*link=new Node{c->id,c,nullptr,nullptr};}
    Complaint* search(int id,string* path=nullptr,int* count=nullptr)const{Node* n=root_;if(path)*path="[";if(count)*count=0;while(n){if(path){if(path->size()>1)*path+=",";*path+=std::to_string(n->id);}if(count)++*count;if(id==n->id)break;n=id<n->id?n->left:n->right;}if(path)*path+="]";return n?n->record:nullptr;}
    string json()const{string s="[";flatten(root_,s);return s+"]";}string ordered()const{string s="[";inOrder(root_,s);return s+"]";}
};
class PayFixSystem {
    ComplaintList list; ComplaintBST index; IdQueue urgentQ,normalQ; int nextId=1001;
    Complaint& require(int id){auto* c=index.search(id);if(!c)throw std::runtime_error("Complaint not found.");return *c;}
    static void change(Complaint& c,const string& status,const string& note,const string& at){c.history.push({c.status,c.note,c.changed});c.status=status;c.note=note;c.changed=at;c.audit.append("Status changed to "+status,at);}
    static string arrayJson(Complaint** arr,int n){string r="[";for(int i=0;i<n;i++){if(i)r+=",";r+=std::to_string(arr[i]->id);}return r+"]";}
public:
    static constexpr int maxCases=500;
    explicit PayFixSystem(bool seed=true){if(seed)seedDemo();}
    int registerComplaint(string customer,string txn,string amount,string issue,bool urgent){
        customer=trim(customer);txn=trim(txn);if(customer.empty()||customer.size()>80)throw std::runtime_error("Enter a customer name (1-80 characters).");
        for(unsigned char c:customer)if(!(std::isalpha(c)||c==' '||c=='-'||c=='\''))throw std::runtime_error("Customer name may contain letters, spaces, hyphens and apostrophes.");
        if(txn.empty()||txn.size()>50)throw std::runtime_error("Enter a transaction reference (1-50 characters).");
        for(char& c:txn){if(!(std::isalnum(static_cast<unsigned char>(c))||c=='-'||c=='_'))throw std::runtime_error("Transaction reference may contain letters, digits, hyphens and underscores.");c=static_cast<char>(std::toupper(static_cast<unsigned char>(c)));}
        long long value=parseAmount(amount);if(!validIssue(issue))throw std::runtime_error("Select a valid issue type.");if(list.size()>=maxCases)throw std::runtime_error("Demo limit of 500 complaints reached.");
        int id=nextId++;auto* c=new Complaint(id,customer,txn,value,issue,urgent,now());list.append(c);index.insert(c);(urgent?urgentQ:normalQ).enqueue(id);return id;
    }
    int processNext(){IdQueue& q=urgentQ.empty()?normalQ:urgentQ;if(q.empty())throw std::runtime_error("No complaints waiting to be processed.");int id=q.front();Complaint& c=require(id);if(c.status!="Registered")throw std::logic_error("Queue invariant violated");change(c,"Under Review","",now());q.dequeue();return id;}
    void resolve(int id,string outcome,string note){Complaint& c=require(id);if(c.status!="Under Review")throw std::runtime_error("Only a complaint under review can be resolved or rejected.");if(outcome!="Resolved"&&outcome!="Rejected")throw std::runtime_error("Choose Resolved or Rejected.");note=trim(note);if(note.empty()||note.size()>500)throw std::runtime_error("Enter a resolution note (1-500 characters).");change(c,outcome,note,now());}
    void undo(int id){Complaint& c=require(id);if(c.history.empty())throw std::runtime_error("No previous status to restore.");string before=c.status;Snapshot s=c.history.pop();if(s.status=="Registered"){(c.urgent?urgentQ:normalQ).restore(id);}c.status=s.status;c.note=s.note;c.changed=s.changed;c.audit.append("Undo: "+before+" to "+s.status,now());}
    Complaint* search(int id)const{return index.search(id);}
    string searchJson(int id)const{string p;int count;Complaint* c=index.search(id,&p,&count);return "{\"found\":"+string(c?"true":"false")+",\"path\":"+p+",\"comparisons\":"+std::to_string(count)+",\"complaint\":"+(c?c->json():"null")+"}";}
    string state()const{return "{\"complaints\":"+list.json()+",\"urgentQueue\":"+urgentQ.json()+",\"routineQueue\":"+normalQ.json()+",\"tree\":"+index.json()+",\"inOrder\":"+index.ordered()+",\"nextId\":"+std::to_string(nextId)+"}";}
    // 5. Stable insertion sort of a temporary C-style pointer array.
    // Strict < preserves registration order for equal amounts. No std::sort.
    string report(bool trace=false)const{
        int n=list.size();if(trace&&n>50)throw std::runtime_error("Step-by-step sorting is limited to 50 cases. The full report still works.");
        std::unique_ptr<Complaint*[]> arr(new Complaint*[n]);int k=0;for(auto* p=list.head();p;p=p->next)arr[k++]=p->value;
        string frames=trace?"[{\"pass\":0,\"key\":null,\"order\":"+arrayJson(arr.get(),n)+",\"comparisons\":0,\"shifts\":0}":"[";
        int comparisons=0,shifts=0;
        for(int i=1;i<n;i++){Complaint* key=arr[i];int j=i-1;while(j>=0){++comparisons;if(arr[j]->amount>=key->amount)break;arr[j+1]=arr[j];++shifts;--j;}arr[j+1]=key;
            if(trace)frames+=",{\"pass\":"+std::to_string(i)+",\"key\":"+std::to_string(key->id)+",\"order\":"+arrayJson(arr.get(),n)+",\"comparisons\":"+std::to_string(comparisons)+",\"shifts\":"+std::to_string(shifts)+"}";
        }
        return "{\"order\":"+arrayJson(arr.get(),n)+",\"comparisons\":"+std::to_string(comparisons)+",\"shifts\":"+std::to_string(shifts)+",\"frames\":"+frames+"]}";
    }
    void seedDemo(){
        // List and queues are seeded in chronological order. Only the initial BST
        // insertion order is mixed, so a useful tree appears during the viva.
        const char* names[]={"Ayesha Khan","Taha Ali","Hadia Aziz","Usman Malik","Mariam Ahmed","Bilal Khan","Sara Noor","Hamza Shah","Zainab Ali","Ali Raza","Fatima Noor","Omar Farooq"};
        long long amounts[]={500000,850000,240000,1200000,1750000,680000,320000,2500000,960000,425000,1500000,850000};
        int issues[]={0,2,1,3,0,4,1,2,3,4,0,2};
        bool urgent[]={false,true,false,false,true,false,false,true,false,false,true,true};
        const int daysAgo[]={6,6,5,4,4,4,3,2,2,1,1,0};
        Complaint* seed[12];
        for(int i=0;i<12;i++){int days=daysAgo[i];seed[i]=new Complaint(nextId++,names[i],"TXN-"+std::to_string(5241+i),amounts[i],issueTypes[issues[i]],urgent[i],now(days));list.append(seed[i]);}
        const int order[]={5,2,8,1,4,7,10,0,3,6,9,11};for(int i:order)index.insert(seed[i]);
        // Historical sample outcomes; live operations always use the queue controller.
        for(int i=0;i<12;i++){auto& c=*seed[i];if(i<6){change(c,"Under Review","",now(daysAgo[i]-1));if(i==0||i==1||i==3)change(c,"Resolved","Simulated refund approved.",now(daysAgo[i]-2));if(i==2)change(c,"Rejected","Sample dispute was not eligible.",now(daysAgo[i]-2));}else{(c.urgent?urgentQ:normalQ).enqueue(c.id);}}
    }
};
} // namespace pf
