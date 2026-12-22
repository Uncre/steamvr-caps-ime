#include "../src/modifiers.h"
#include "../src/http_policy.h"
#include <cassert>
#include <iostream>

int main() {
    using namespace jis;
    Modifiers m;
    auto click=[&](unsigned bit,Time t) {
        m.event(Op::down,bit,t);
        m.event(Op::up,bit,t+10);
    };
    click(1,1);click(1,401);click(4,450);
    assert(m.lock==1 && m.once==4);
    m.scroll(500);m.scroll(800);
    m.tick(1299);assert(m.once==4);
    m.tick(1300);assert(!m.once && m.lock==1);
    click(1,1500);assert(!m.lock);
    click(2,1600);click(2,2001);assert(!m.once && !m.lock);
    click(8,2100);assert(m.winTap);
    for(unsigned b=1;b<=8;b*=2) {
        m.event(Op::down,b,3000);
    }
    m.tick(3499);assert(m.once==7 && !m.lock);
    m.tick(3500);assert(!m.once && m.lock==15);
    m.event(Op::up,8,3501);assert(!m.winTap);
    m.clear(15);
    click(1,4000);m.scroll(4100);click(2,4250);
    m.tick(4600);assert(m.once==2);
    std::string prefix="POST /jis/0123456789abcdef0123456789abcdef/";
    std::string headers=" HTTP/1.1\r\nHost: 127.0.0.1:27391\r\nOrigin: https://steamloopback.host\r\nX-SteamVR-Caps-IME: 4\r\n\r\n";
    const std::string dashboard=" HTTP/1.1\r\nHost: 127.0.0.1:27391\r\nOrigin: http://127.0.0.1:27062\r\nX-SteamVR-Caps-IME: 4\r\n\r\n";
    assert(capsime::classify_request("GET /pad"+dashboard)==capsime::Request::reject);
    std::string socket="GET /pad HTTP/1.1\r\nHost: localhost:27391\r\nOrigin: http://127.0.0.1:27062\r\nUpgrade: websocket\r\nConnection: Upgrade\r\nSec-WebSocket-Version: 13\r\nSec-WebSocket-Key: dGhlIHNhbXBsZSBub25jZQ==\r\n\r\n";
    assert(capsime::classify_request(socket)==capsime::Request::pad);
    socket.replace(socket.find("27062"),5,"27061");
    assert(capsime::classify_request(socket)==capsime::Request::reject);
    assert(capsime::classify_request("GET /pad"+headers)==capsime::Request::reject);
    assert(capsime::classify_request(prefix+"2/down/29"+dashboard)==capsime::Request::reject);
    Message msg{};
    for(auto s:{"1/open/0","2/down/29","3/tap/328","4/up/29","5/close/0","6/consume/0"})
        assert(capsime::classify_request(prefix+s+headers,nullptr,&msg)==capsime::Request::jis_key);
    for(auto s:{"2/open/0","3/down/30","4/tap/29","5/tap/500","6/up/-1","7/sync/2","8/close/0x","9/consume/30"})
        assert(capsime::classify_request(prefix+s+headers)==capsime::Request::reject);
    std::cout<<"PASS: JIS protocol and modifier transitions\n";
}
