#include "../src/desktop_input.h"
#include <cassert>
#include <vector>
#include <iostream>
static std::vector<INPUT> sent;
static bool japanese;
static SHORT mockMapping(WCHAR c,HKL) {
    if(c=='=') return VK_OEM_PLUS;
    if(c=='"') return 0x100|VK_OEM_7;
    return -1;
}
static UINT translate(UINT key,UINT,HKL) {
    if(key==41) return japanese?0xf3:VK_OEM_3;
    return key==VK_OEM_PLUS?13:40;
}
static UINT record(UINT count,INPUT* data,int) {
    sent.assign(data,data+count);
    return count;
}
#define SendInput record
#define VkKeyScanExW mockMapping
#define MapVirtualKeyExW translate
#define GetAsyncKeyState(k) ((void)(k),0)
#define GetForegroundWindow() ((HWND)1)
#define GetWindowThreadProcessId(h,p) 1
#define GetGUIThreadInfo(t,p) ((void)(t),false)
#define GetKeyboardLayout(t) ((HKL)1)
#include "../src/desktop_input.cpp"
int main() {
    auto tap=[](unsigned code,unsigned held) {
        sent.clear();
        assert(capsime::send_jis(capsime::focused_input(),code,held));
    };
    for(auto code:{328,331,333,336,284,309}) {
        tap(code,0);
        assert(sent.size()==2 && (sent.front().ki.dwFlags&KEYEVENTF_EXTENDEDKEY));
        tap(code-256,0);
        assert(sent.size()==2 && !(sent.front().ki.dwFlags&KEYEVENTF_EXTENDEDKEY));
    }
    tap(12,4);
    assert(sent.size()==4 && sent[0].ki.wScan==42 && (sent[0].ki.dwFlags&KEYEVENTF_KEYUP));
    assert(sent[1].ki.wScan==13 && sent[3].ki.wScan==42 && !(sent[3].ki.dwFlags&KEYEVENTF_KEYUP));
    tap(3,4);assert(sent.size()==2 && sent[0].ki.wScan==40);
    tap(3,5);assert(sent.size()==2 && sent[0].ki.wScan==3);
    japanese=true;
    tap(3,4);assert(sent.size()==2 && sent[0].ki.wScan==3);
    tap(58,0);assert(sent.size()==4 && sent[1].ki.wScan==58);
    std::cout<<"PASS: JIS symbols, shortcuts and extended navigation"<<std::endl;
}
