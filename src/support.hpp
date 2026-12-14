#pragma once
#include <string>
#include <stdexcept>
#include <sstream>
#include <iomanip>
#include <ctime>
#include <chrono>
#include <cctype>
#include <memory>
#include <vector>

// Supporting functions for input validation, currency, timestamps and JSON.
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
static const char* const issueTypes[]={"Debited, not credited","Duplicate charge","ATM cash not dispensed","Reversal not received","Wrong amount charged"};
inline bool validIssue(const string& s){for(auto t:issueTypes)if(s==t)return true;return false;}
inline string idLabel(int id){return "PF-"+std::to_string(id);}
inline string normalizeTxn(string txn){
    txn=trim(txn);
    if(txn.empty()||txn.size()>50)throw std::runtime_error("Enter a transaction reference (1-50 characters).");
        for(char& c:txn){if(!(std::isalnum(static_cast<unsigned char>(c))||c=='-'||c=='_'))throw std::runtime_error("Transaction reference may contain letters, digits, hyphens and underscores.");c=static_cast<char>(std::toupper(static_cast<unsigned char>(c)));}
    return txn;
}

} // namespace pf
