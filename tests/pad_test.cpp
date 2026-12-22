#define WIN32_LEAN_AND_MEAN
#include <winsock2.h>
#include <windows.h>
#include <string>
#include <cassert>
#include <iostream>
#include "../src/pad_socket.h"
int main() {
    assert(jis::accept_key("dGhlIHNhbXBsZSBub25jZQ==")=="s3pPLMBiTxaQ9kYGzzhZRbK+xOo=");
    WSADATA data{};
    assert(!WSAStartup(MAKEWORD(2,2),&data));
    SOCKET listener=socket(AF_INET,SOCK_STREAM,IPPROTO_TCP);
    sockaddr_in addr{};
    addr.sin_family=AF_INET;addr.sin_addr.s_addr=htonl(INADDR_LOOPBACK);
    int size=sizeof(addr);
    assert(!bind(listener,reinterpret_cast<sockaddr*>(&addr),size));
    assert(!getsockname(listener,reinterpret_cast<sockaddr*>(&addr),&size));
    assert(!listen(listener,1));
    SOCKET peer=socket(AF_INET,SOCK_STREAM,IPPROTO_TCP);
    assert(!connect(peer,reinterpret_cast<sockaddr*>(&addr),size));
    jis::PadSocket pad;
    assert(pad.open(accept(listener,nullptr,nullptr),"dGhlIHNhbXBsZSBub25jZQ=="));
    pad.update(false);pad.update(true);pad.update(true);pad.update(false);
    pad.close();
    char block[512];
    std::string response;
    for(int count;(count=recv(peer,block,sizeof(block),0))>0;) response.append(block,count);
    assert(response.find("101 Switching Protocols")!=std::string::npos);
    assert(response.substr(response.find("\r\n\r\n")+4)=="\x81\x01" "0" "\x81\x01" "1" "\x81\x01" "0");
    closesocket(listener);closesocket(peer);WSACleanup();
    std::cout<<"PASS: WebSocket handshake and pad transitions"<<std::endl;
}
