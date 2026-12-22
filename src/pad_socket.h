#pragma once
#include <wincrypt.h>
namespace jis {
// RFC 6455 server handshake. The dashboard only receives a single state bit.
inline std::string accept_key(const std::string& nonce) {
    auto text=nonce+"258EAFA5-E914-47DA-95CA-C5AB0DC85B11";
    BYTE digest[20]{};
    DWORD count=sizeof(digest);
    if(!CryptHashCertificate(0,CALG_SHA1,0,reinterpret_cast<const BYTE*>(text.data()),text.size(),digest,&count)) return {};
    char encoded[32]{};
    DWORD size=sizeof(encoded);
    if(!CryptBinaryToStringA(digest,count,CRYPT_STRING_BASE64|CRYPT_STRING_NOCRLF,encoded,&size)) return {};
    return encoded;
}
struct PadSocket {
    SOCKET client=INVALID_SOCKET;
    int last=-1;
    void close() {
        if(client!=INVALID_SOCKET) closesocket(client);
        client=INVALID_SOCKET;
        last=-1;
    }
    ~PadSocket() {close();}
    bool open(SOCKET peer,const std::string& nonce) {
        auto key=accept_key(nonce);
        if(key.empty()) return false;
        std::string headers="HTTP/1.1 101 Switching Protocols\r\nUpgrade: websocket\r\nConnection: Upgrade\r\nSec-WebSocket-Accept: "+key+"\r\n\r\n";
        int length=static_cast<int>(headers.size());
        if(send(peer,headers.data(),length,0)!=length) return false;
        close();
        client=peer;
        return true;
    }
    void update(bool expanded) {
        if(client==INVALID_SOCKET || last==expanded) return;
        const char frame[]={char(0x81),1,expanded?'1':'0'};
        if(send(client,frame,3,0)!=3) close();
        else last=expanded;
    }
};
}
