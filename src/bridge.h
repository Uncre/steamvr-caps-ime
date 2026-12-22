#pragma once
#include "jis.h"
#include <vector>
namespace jis {
struct Bridge {
    HANDLE process{}, input{}, output{};
    unsigned owned{};
    bool start(std::wstring dll) {
        auto exe=dll.substr(0,dll.find_last_of(L"\\/")+1)+L"CapsImeInput.exe";
        wchar_t server[32768]{};
        GetModuleFileNameW(nullptr,server,32768);
        std::wstring cmd=L"\""+exe+L"\" \""+server+L"\"";
        HANDLE child[2]{};
        SECURITY_ATTRIBUTES sa{sizeof(sa),nullptr,TRUE};
        bool ok=CreatePipe(&child[0],&input,&sa,0) && CreatePipe(&output,&child[1],&sa,0)
            && SetHandleInformation(input,HANDLE_FLAG_INHERIT,0) && SetHandleInformation(output,HANDLE_FLAG_INHERIT,0);
        SIZE_T size=0;
        InitializeProcThreadAttributeList(nullptr,1,0,&size);
        std::vector<char> buffer(size);
        STARTUPINFOEXW info{};
        info.StartupInfo.cb=sizeof(info);
        info.StartupInfo.dwFlags=STARTF_USESTDHANDLES;
        info.StartupInfo.hStdInput=child[0];
        info.StartupInfo.hStdOutput=info.StartupInfo.hStdError=child[1];
        info.lpAttributeList=reinterpret_cast<LPPROC_THREAD_ATTRIBUTE_LIST>(buffer.data());
        PROCESS_INFORMATION pi{};
        if(ok && InitializeProcThreadAttributeList(info.lpAttributeList,1,0,&size)) {
            ok=UpdateProcThreadAttribute(info.lpAttributeList,0,PROC_THREAD_ATTRIBUTE_HANDLE_LIST,child,sizeof(child),nullptr,nullptr)
                && CreateProcessW(exe.c_str(),cmd.data(),nullptr,nullptr,TRUE,CREATE_NO_WINDOW|EXTENDED_STARTUPINFO_PRESENT,
                    nullptr,nullptr,&info.StartupInfo,&pi);
            DeleteProcThreadAttributeList(info.lpAttributeList);
        } else ok=false;
        for(auto h:child) if(h) CloseHandle(h);
        if(ok) {process=pi.hProcess;CloseHandle(pi.hThread);}
        return ok;
    }
    bool call(const Message& msg,Reply& r) {
        DWORD n{};
        if(!input || !WriteFile(input,&msg,sizeof(msg),&n,nullptr) || n!=sizeof(msg)) return false;
        auto until=GetTickCount64()+950;
        while(GetTickCount64()<until && PeekNamedPipe(output,nullptr,0,nullptr,&n,nullptr)) {
            if(n>=sizeof(r) && ReadFile(output,&r,sizeof(r),&n,nullptr) && n==sizeof(r)) {
                owned=r.owned;
                return true;
            }
            if(WaitForSingleObject(process,2)!=WAIT_TIMEOUT) break;
        }
        CloseHandle(input);input=nullptr;
        return false;
    }
    void check() {
        if(process && WaitForSingleObject(process,0)==WAIT_OBJECT_0) {
            DWORD result=1;
            GetExitCodeProcess(process,&result);
            if(result) {
                for(unsigned i=0;i<4;i++) if(owned&(1u<<i)) {
                    const BYTE keys[]={VK_LCONTROL,VK_LMENU,VK_LSHIFT,VK_LWIN};
                    keybd_event(keys[i],0,KEYEVENTF_KEYUP,0);
                }
            }
            CloseHandle(process);process=nullptr;
        }
    }
    void stop() {
        if(input) CloseHandle(input);
        if(output) CloseHandle(output);
        input=output=nullptr;
        if(process) {WaitForSingleObject(process,1500);check();}
        if(process) {CloseHandle(process);process=nullptr;}
    }
};
}
