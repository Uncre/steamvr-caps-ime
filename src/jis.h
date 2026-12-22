#pragma once
#include <charconv>
#include <string_view>
namespace jis {
enum class Op { open, sync, close, down, up, cancel, tap, consume };
struct Message { char id[32]{}; unsigned seq{}, code{}; Op op{}; };
struct Reply { unsigned once{}, lock{}, owned{}, leds{}; int mask{}; bool ok{}; };
inline int bit(unsigned c) {
    return c==29 || c==285 ? 1 : c==56 ? 2 : c==42 || c==54 ? 4 : c==347 ? 8 : 0;
}
inline bool allowed(unsigned c) {
    if (bit(c)) return false;
    if ((c>=1 && c<=83) || c==87 || c==88 || c==112 || c==115 || c==121 || c==123 || c==125) return true;
    switch(c) {
        case 284: case 309: case 311: case 325: case 327: case 328: case 329:
        case 331: case 333: case 335: case 336: case 337: case 338: case 339: case 349:return true;
        default:return false;
    }
}
inline bool parse(std::string_view p, Message& m) {
    if (p.substr(0,5)!="/jis/") return false;
    p.remove_prefix(5);
    if(p.size()<33 || p[32]!='/' || p.substr(0,32).find_first_not_of("0123456789abcdef")!=p.npos) return false;
    p.copy(m.id,32); p.remove_prefix(33);
    auto number=[](std::string_view s,unsigned& n){
        auto r=std::from_chars(s.data(),s.data()+s.size(),n);
        return r.ec==std::errc{} && r.ptr==s.data()+s.size();
    };
    auto i=p.find('/');
    if(i==p.npos || !number(p.substr(0,i),m.seq) || !m.seq) return false;
    p.remove_prefix(i+1); i=p.find('/');
    if(i==p.npos || !number(p.substr(i+1),m.code)) return false;
    auto name=p.substr(0,i);
    if(name=="open") {m.op=Op::open;return m.seq==1 && m.code<=1;}
    if(name=="sync") {m.op=Op::sync;return m.code<=1;}
    if(name=="close") {m.op=Op::close;return !m.code;}
    if(name=="consume") {m.op=Op::consume;return !m.code;}
    if(name=="tap") {m.op=Op::tap;return allowed(m.code);}
    if(name=="down") m.op=Op::down;
    else if(name=="up") m.op=Op::up;
    else if(name=="cancel") m.op=Op::cancel;
    else return false;
    return bit(m.code)!=0;
}
}
