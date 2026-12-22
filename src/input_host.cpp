#define WIN32_LEAN_AND_MEAN
#define NOMINMAX
#include <windows.h>
#include <string>
#include <cstring>
#include <atomic>
#include "modifiers.h"
#include "desktop_input.h"
#include "mask.h"

namespace {
using namespace jis;
Modifiers mods;
unsigned owned{}, mouse{};
Time releaseAt{};
// OpenVR may take several seconds to negotiate its app key. Never block
// keyboard delivery, the mouse hook or the release deadline on that work.
std::atomic<int> requested{0}, maskResult{-1};
HANDLE wake{};
void setMask(bool folded) {
    if(requested.exchange(folded?1:0)!=(folded?1:0)) SetEvent(wake);
}
DWORD WINAPI runMask(void* server) {
    Mask mask;
    mask.init(static_cast<const wchar_t*>(server));
    for(;;) {
        int mode=requested.load();
        if(mode<0) return 0;
        mask.set(mode==1);
        maskResult=mask.result;
        WaitForSingleObject(wake,mode==1?350:INFINITE);
    }
}
const WORD keys[]={VK_LCONTROL,VK_LMENU,VK_LSHIFT,VK_LWIN};
bool change(WORD vk,bool down) {
    INPUT k{};
    k.type=INPUT_KEYBOARD;
    k.ki.wVk=vk;
    k.ki.dwFlags=(down?0:KEYEVENTF_KEYUP)|(vk==VK_LWIN?KEYEVENTF_EXTENDEDKEY:0);
    k.ki.dwExtraInfo=0x53564349;
    return SendInput(1,&k,sizeof(k))==1;
}
bool apply() {
    for(unsigned i=0;i<4;i++) {
        unsigned b=1u<<i;
        bool need=(mods.once|mods.lock)&b;
        if(need && !(owned&b)) {
            if(GetAsyncKeyState(keys[i])&0x8000) continue;
            if(!change(keys[i],true)) return false;
            owned|=b;
        } else if(!need && (owned&b)) {
            if(!change(keys[i],false)) return false;
            owned&=~b;
        }
    }
    return true;
}
LRESULT CALLBACK mouseHook(int n,WPARAM w,LPARAM p) {
    if(n==HC_ACTION && mods.once) {
        switch(w) {
            case WM_MOUSEWHEEL:case WM_MOUSEHWHEEL:mods.scroll(GetTickCount64());break;
            case WM_LBUTTONDOWN:case WM_RBUTTONDOWN:case WM_MBUTTONDOWN:case WM_XBUTTONDOWN:
                mouse=mods.once;mods.wheel=0;break;
            case WM_LBUTTONUP:case WM_RBUTTONUP:case WM_MBUTTONUP:case WM_XBUTTONUP:
                if(mouse) releaseAt=GetTickCount64()+25;
                break;
        }
    }
    return CallNextHookEx(nullptr,n,w,p);
}
void reset() {
    mods={};mouse=0;releaseAt=0;apply();setMask(false);
}
bool dispatch(const Message& m,Time now) {
    if(m.op==Op::close) {reset();return true;}
    if(m.op==Op::open || m.op==Op::sync) {setMask(!m.code);return true;}
    if(m.op==Op::tap || m.op==Op::consume) {
        bool ok=m.op==Op::consume || capsime::send_jis(capsime::focused_input(),m.code,owned);
        mods.clear(mods.once);mouse=0;
        return apply() && ok;
    }
    unsigned b=bit(m.code);
    mouse&=~b;
    mods.event(m.op,b,now);
    if(mods.winTap && change(VK_LWIN,true)) change(VK_LWIN,false);
    return apply();
}
}
int wmain(int argc,wchar_t** argv) {
    if(argc!=2) return 1;
    auto in=GetStdHandle(STD_INPUT_HANDLE),out=GetStdHandle(STD_OUTPUT_HANDLE);
    if(GetFileType(in)!=FILE_TYPE_PIPE || GetFileType(out)!=FILE_TYPE_PIPE) return 2;
    Message current{};
    Time last{};
    HHOOK hook{};
    wake=CreateEventW(nullptr,FALSE,FALSE,nullptr);
    HANDLE worker=CreateThread(nullptr,0,runMask,argv[1],0,nullptr);
    for(;;) {
        MSG msg{};
        while(PeekMessageW(&msg,nullptr,0,0,PM_REMOVE)) DispatchMessageW(&msg);
        auto now=GetTickCount64();
        if(last && now-last>2200) {reset();last=0;}
        if(releaseAt && now>=releaseAt) {mods.clear(mouse&mods.once);mouse=0;releaseAt=0;}
        mods.tick(now);
        apply();
        if(mods.once && !hook) hook=SetWindowsHookExW(WH_MOUSE_LL,mouseHook,GetModuleHandleW(nullptr),0);
        if(!mods.once && hook) {UnhookWindowsHookEx(hook);hook=nullptr;}
        DWORD n{};
        if(!PeekNamedPipe(in,nullptr,0,nullptr,&n,nullptr)) break;
        if(n<sizeof(Message)) {MsgWaitForMultipleObjects(0,nullptr,FALSE,4,QS_ALLINPUT);continue;}
        Message m{};
        if(!ReadFile(in,&m,sizeof(m),&n,nullptr) || n!=sizeof(m)) break;
        Reply r{};
        bool same=!std::memcmp(m.id,current.id,32);
        if(m.op==Op::open && !same) {
            reset();

            current=m;last=GetTickCount64();
            r.ok=dispatch(m,last);
        } else if(same && last && m.seq==current.seq+1) {
            current=m;last=m.op==Op::close?0:now;
            r.ok=dispatch(m,now);
        } else if(same) {reset();last=0;}
        r.once=mods.once;r.lock=mods.lock;r.owned=owned;r.mask=maskResult.load();
        r.leds=(GetKeyState(VK_CAPITAL)&1)|((GetKeyState(VK_NUMLOCK)&1)<<1)|((GetKeyState(VK_SCROLL)&1)<<2);
        if(!WriteFile(out,&r,sizeof(r),&n,nullptr)) break;
    }
    if(hook) UnhookWindowsHookEx(hook);
    reset();
    requested=-1;
    SetEvent(wake);
    if(worker) {WaitForSingleObject(worker,4000);CloseHandle(worker);}
    CloseHandle(wake);
    return owned?3:0;
}
