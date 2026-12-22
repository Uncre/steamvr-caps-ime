#define WIN32_LEAN_AND_MEAN
#define NOMINMAX
#include <windows.h>
#include <cassert>
#include <cstring>
#include <string>
#include <iostream>
#include "../src/bridge.h"
int wmain(int argc,wchar_t** argv) {
    assert(argc==2);
    jis::Bridge b;
    assert(b.start(argv[1]));
    jis::Reply r{};
    jis::Message m{};
    memset(m.id,'f',32);
    m.seq=1;m.op=jis::Op::open;
    assert(b.call(m,r) && r.ok && !r.owned);
    m.seq++;m.op=jis::Op::sync;
    assert(b.call(m,r) && r.ok);
    m.seq++;m.op=jis::Op::consume;
    assert(b.call(m,r) && r.ok && !r.owned);
    assert(b.call(m,r) && !r.ok);
    m.seq++;assert(b.call(m,r) && !r.ok);
    m.id[0]='a';m.seq=1;m.op=jis::Op::open;
    assert(b.call(m,r) && r.ok);
    Sleep(2300);
    m.seq++;m.op=jis::Op::sync;
    assert(b.call(m,r) && !r.ok);
    b.stop();
    std::cout<<"PASS: helper handshake, duplicate rejection and expiry"<<std::endl;
    return 0;
}
