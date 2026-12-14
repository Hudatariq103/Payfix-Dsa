// PayFix local HTTP adapter. All domain logic lives in payfix.hpp.
#include "payfix_web.hpp"
#include <iostream>
#include <fstream>
#include <map>
#include <algorithm>
#include <cstdlib>
#include <cerrno>
#ifdef _WIN32
#define WIN32_LEAN_AND_MEAN
#ifndef NOMINMAX
#define NOMINMAX
#endif
#include <winsock2.h>
#include <ws2tcpip.h>
using Socket=SOCKET;
constexpr Socket badSocket=INVALID_SOCKET;
void closeSocket(Socket s){closesocket(s);}
#else
#include <sys/socket.h>
#include <netinet/in.h>
#include <unistd.h>
#include <signal.h>
using Socket=int;
constexpr Socket badSocket=-1;
void closeSocket(Socket s){close(s);}
#endif
using namespace std;
using pf::PayFixSystem;
using Fields=map<string,string>; // HTTP transport metadata only, not a course data structure.
struct Request {string method,path,query,body;Fields headers;};
struct Response {int status;string mime,body;};
string lower(string s){for(char& c:s)c=static_cast<char>(tolower(static_cast<unsigned char>(c)));return s;}
int hexval(char c){if(c>='0'&&c<='9')return c-'0';if(c>='a'&&c<='f')return c-'a'+10;if(c>='A'&&c<='F')return c-'A'+10;return -1;}
string decode(const string& s){string r;for(size_t i=0;i<s.size();i++){char c=s[i];if(c=='+')r+=' ';else if(c=='%'){if(i+2>=s.size()||hexval(s[i+1])<0||hexval(s[i+2])<0)throw runtime_error("Invalid URL encoding.");char v=static_cast<char>(16*hexval(s[i+1])+hexval(s[i+2]));if(v==0)throw runtime_error("Invalid input.");r+=v;i+=2;}else r+=c;}return r;}
Fields fields(const string& data){Fields f;size_t start=0;while(start<data.size()){size_t end=data.find('&',start);if(end==string::npos)end=data.size();string item=data.substr(start,end-start);size_t eq=item.find('=');if(eq!=string::npos)f[decode(item.substr(0,eq))]=decode(item.substr(eq+1));start=end+1;}return f;}
string val(const Fields& f,const string& key){auto i=f.find(key);return i==f.end()?"":i->second;}
Response json(string body,int code=200){return {code,"application/json; charset=utf-8",std::move(body)};}
Response error(int code,const string& msg){return json("{\"error\":"+pf::quote(msg)+"}",code);}
Request readRequest(Socket s){
    string raw;char buf[4096];size_t split;
    while((split=raw.find("\r\n\r\n"))==string::npos){int n=recv(s,buf,sizeof(buf),0);if(n<=0)throw runtime_error("Incomplete request.");raw.append(buf,n);if(raw.size()>32768)throw runtime_error("Request headers too large.");}
    if(split>16384)throw runtime_error("Request headers too large.");
    istringstream in(raw.substr(0,split));Request req;string target,version,line;if(!(in>>req.method>>target>>version))throw runtime_error("Invalid request.");getline(in,line);
    while(getline(in,line)){auto p=line.find(':');if(p!=string::npos)req.headers[lower(pf::trim(line.substr(0,p)))]=pf::trim(line.substr(p+1));}
    auto q=target.find('?');req.path=target.substr(0,q);if(q!=string::npos)req.query=target.substr(q+1);
    if(req.headers.count("transfer-encoding"))throw runtime_error("Chunked request bodies are unsupported.");
    size_t size=0;string length=val(req.headers,"content-length");if(!length.empty()){if(length.size()>5)throw runtime_error("Request body too large.");for(char c:length){if(c<'0'||c>'9')throw runtime_error("Invalid content length.");size=size*10+c-'0';}if(size>16384)throw runtime_error("Request body too large.");}
    req.body=raw.substr(split+4);while(req.body.size()<size){int n=recv(s,buf,sizeof(buf),0);if(n<=0)throw runtime_error("Incomplete request body.");req.body.append(buf,n);}req.body.resize(size);return req;
}
string reason(int n){switch(n){case 200:return "OK";case 201:return "Created";case 400:return "Bad Request";case 403:return "Forbidden";case 404:return "Not Found";case 405:return "Method Not Allowed";default:return "Internal Server Error";}}
void sendAll(Socket s,const string& bytes){size_t sent=0;while(sent<bytes.size()){size_t count=min<size_t>(bytes.size()-sent,65536);int n=send(s,bytes.data()+sent,static_cast<int>(count),0);if(n<=0)return;sent+=n;}}
void reply(Socket s,const Response& r){ostringstream out;out<<"HTTP/1.1 "<<r.status<<" "<<reason(r.status)<<"\r\nContent-Type: "<<r.mime<<"\r\nContent-Length: "<<r.body.size()<<"\r\nCache-Control: no-store\r\nConnection: close\r\nX-Content-Type-Options: nosniff\r\nContent-Security-Policy: default-src 'self'; script-src 'self'; style-src 'self' 'unsafe-inline'; img-src 'self' data:; connect-src 'self'; frame-ancestors 'none'; base-uri 'none'; form-action 'self'\r\n\r\n";sendAll(s,out.str());sendAll(s,r.body);}
Response serve(const Request& r,unique_ptr<PayFixSystem>& app,int port){
    // Only localhost hostnames and a matching Origin are allowed.
    string host=val(r.headers,"host"), expected="127.0.0.1:"+to_string(port), local="localhost:"+to_string(port);
    if(host!=expected&&host!=local)return error(403,"PayFix is local only. Open http://"+expected+".");
    if(r.path.rfind("/api/",0)==0){
        if(r.method=="GET"){
            if(r.path=="/api/state")return json(app->state());
            if(r.path=="/api/search")return json(app->searchJson(pf::parseId(val(fields(r.query),"id"))));
            if(r.path=="/api/transaction")return json(app->transactionJson(val(fields(r.query),"txnId")));
            if(r.path=="/api/report")return json(app->report(val(fields(r.query),"trace")=="1"));
        }else if(r.method=="POST"){
            string origin=val(r.headers,"origin");if((!origin.empty()&&origin!="http://"+host)||val(r.headers,"x-payfix-request")!="1")return error(403,"Only the local PayFix interface can change records.");
            if(val(r.headers,"content-type").rfind("application/x-www-form-urlencoded",0)!=0)return error(400,"Expected form-encoded data.");
            auto f=fields(r.body);
            if(r.path=="/api/register"){string urgency=val(f,"urgency");if(urgency!="urgent"&&urgency!="routine")throw runtime_error("Choose urgent or routine.");int id=app->registerComplaint(val(f,"customer"),val(f,"txnId"),val(f,"amount"),val(f,"issue"),urgency=="urgent");return json("{\"id\":"+to_string(id)+"}",201);}
            if(r.path=="/api/process")return json("{\"id\":"+to_string(app->processNext())+"}");
            if(r.path=="/api/resolve"){app->resolve(pf::parseId(val(f,"id")),val(f,"outcome"),val(f,"note"));return json("{\"ok\":true}");}
            if(r.path=="/api/undo"){app->undo(pf::parseId(val(f,"id")));return json("{\"ok\":true}");}
            if(r.path=="/api/reset"){app=make_unique<PayFixSystem>();return json("{\"ok\":true}");}
        }else return error(405,"Method not allowed.");
        return error(404,"API endpoint not found.");
    }
    if(r.method!="GET")return error(405,"Method not allowed.");
    // Explicit whitelist, no arbitrary filesystem paths.
    string file,mime;if(r.path=="/"||r.path=="/index.html"){file="web/index.html";mime="text/html; charset=utf-8";}else if(r.path=="/styles.css"){file="web/styles.css";mime="text/css; charset=utf-8";}else if(r.path=="/app.js"){file="web/app.js";mime="application/javascript; charset=utf-8";}else if(r.path=="/favicon.svg"){file="web/favicon.svg";mime="image/svg+xml";}else return error(404,"Page not found.");
    ifstream in(file,ios::binary);if(!in)return error(500,"Start PayFix from the project directory (where web/ is located).");ostringstream out;out<<in.rdbuf();return {200,mime,out.str()};
}
int runTests(){int count=0;auto check=[&](bool ok,const string& name){if(!ok)throw runtime_error("FAIL: "+name);cout<<"PASS: "<<name<<'\n';++count;};auto rejects=[](auto f){try{f();return false;}catch(const runtime_error&){return true;}};
    PayFixSystem p(false);auto add=[&](string name,string amount,bool urgent){return p.registerComplaint(name,"txn-1",amount,pf::issueTypes[0],urgent);};
    int a=add("Ayesha","12.50",false), b=add("Hadia","100",true), c=add("Taha","100",true), d=add("Sara","5",false);
    check(a==1001&&d==1004,"Sequential unique IDs");check(p.search(a)->txnId=="TXN-1","Normalized transaction ID");check(p.search(a)->amount==1250,"Exact paisa arithmetic");check(p.search(9999)==nullptr,"BST missing ID");check(p.searchJson(b).find("\"path\":[1001,1002]")!=string::npos,"Actual BST comparison path");check(p.state().find("\"inOrder\":[1001,1002,1003,1004]")!=string::npos,"BST traversal");
    check(p.processNext()==b&&p.processNext()==c,"Urgent first and FIFO within urgent");check(p.processNext()==a&&p.processNext()==d,"Routine FIFO");check(rejects([&]{p.processNext();}),"Empty queue rejected");
    p.resolve(b,"Resolved","Approved");check(p.search(b)->status=="Resolved"&&p.search(b)->history.size()==2,"Stack push and resolution");p.undo(b);check(p.search(b)->status=="Under Review"&&p.search(b)->note.empty(),"Undo resolution restores note and status");p.undo(b);p.undo(c);check(p.search(b)->status=="Registered"&&p.state().find("\"urgentQueue\":[1002,1003]")!=string::npos,"Undo returns cases to original FIFO order");check(rejects([&]{p.undo(b);}),"Empty stack rejected");check(p.processNext()==b,"Restored queue processes correctly");check(p.search(b)->audit.json().find("Undo:")!=string::npos,"Audit preserved on stack pop");
    check(rejects([&]{p.resolve(c,"Resolved","Not reviewed");}),"Cannot bypass queue");check(rejects([&]{p.resolve(b,"Resolved"," ");}),"Resolution note required");p.resolve(b,"Rejected","Not eligible");check(rejects([&]{p.resolve(b,"Resolved","Again");}),"Closed status cannot be overwritten");check(p.report(true).find("\"order\":[1002,1003,1001,1004]")!=string::npos,"Stable descending insertion sort");check(p.state().find("\"complaints\":[{\"id\":1001")!=string::npos,"Sort leaves linked list unchanged");
    check(rejects([&]{add("Ayesha","-4",true);})&&rejects([&]{add("Ayesha","5.123",true);})&&rejects([&]{add("Ayesha","3e3",true);}),"Invalid amount rejected");check(rejects([&]{add("123","50",false);}),"Invalid name rejected");check(rejects([&]{pf::parseId("PF-12x");}),"Invalid ID rejected");PayFixSystem sample;check(sample.state().find("\"nextId\":1013")!=string::npos&&sample.state().find("\"urgentQueue\":[1008,1011,1012]")!=string::npos,"Sample data and queue consistency");
    cout<<"ALL "<<count<<" CORE TESTS PASSED\n";return 0;
}
int main(int argc,char** argv){try{if(argc>1&&string(argv[1])=="--test")return runTests();int port=8080;if(argc>1){port=stoi(argv[1]);if(port<1024||port>65535)throw runtime_error("Port must be 1024-65535.");}
#ifdef _WIN32
    WSADATA wsa;if(WSAStartup(MAKEWORD(2,2),&wsa)!=0)throw runtime_error("Winsock initialization failed.");
#else
    signal(SIGPIPE,SIG_IGN);
#endif
    Socket server=socket(AF_INET,SOCK_STREAM,IPPROTO_TCP);if(server==badSocket)throw runtime_error("Cannot create server socket.");
#ifdef _WIN32
    BOOL exclusive=TRUE;setsockopt(server,SOL_SOCKET,SO_EXCLUSIVEADDRUSE,reinterpret_cast<const char*>(&exclusive),sizeof(exclusive));
#else
    int reuse=1;setsockopt(server,SOL_SOCKET,SO_REUSEADDR,&reuse,sizeof(reuse));
#endif
    sockaddr_in address{};address.sin_family=AF_INET;address.sin_port=htons(static_cast<unsigned short>(port));address.sin_addr.s_addr=htonl(INADDR_LOOPBACK);
    if(bind(server,reinterpret_cast<sockaddr*>(&address),sizeof(address))!=0||listen(server,16)!=0){closeSocket(server);throw runtime_error("Cannot listen on port "+to_string(port)+". Try another port, e.g. 8081.");}
    auto app=make_unique<PayFixSystem>();cout<<"PayFix | C++17 DSA web application\nOpen http://127.0.0.1:"<<port<<"\nDemo data is in memory. Ctrl+C stops the server.\n"<<flush;
    while(true){Socket client=accept(server,nullptr,nullptr);if(client==badSocket)continue;
#ifdef _WIN32
        DWORD timeout=3000;setsockopt(client,SOL_SOCKET,SO_RCVTIMEO,reinterpret_cast<const char*>(&timeout),sizeof(timeout));setsockopt(client,SOL_SOCKET,SO_SNDTIMEO,reinterpret_cast<const char*>(&timeout),sizeof(timeout));
#else
        timeval timeout{3,0};setsockopt(client,SOL_SOCKET,SO_RCVTIMEO,&timeout,sizeof(timeout));setsockopt(client,SOL_SOCKET,SO_SNDTIMEO,&timeout,sizeof(timeout));
#endif
        try{auto r=readRequest(client);reply(client,serve(r,app,port));}catch(const runtime_error& e){reply(client,error(400,e.what()));}catch(const exception& e){cerr<<e.what()<<'\n';reply(client,error(500,"Internal server error."));}closeSocket(client);
    }
}catch(const exception& e){cerr<<e.what()<<'\n';return 1;}}
