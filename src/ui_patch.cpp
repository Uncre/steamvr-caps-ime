#define WIN32_LEAN_AND_MEAN
#define NOMINMAX
#include <windows.h>
#include <string>
#include "ui_patch.h"

namespace capsime {
namespace {
constexpr char marker[]="/* SteamVR Caps IME v3 */";
constexpr char legacy_anchor[]="const g=u.s_keyToggleData[t];if(g)";
constexpr char module_anchor[]="if(u)u===`CapsLock`";
constexpr char props[]="Arrows:t.bShowArrowKeys";
constexpr char status_prop[]="capsImeStatus:t,";
constexpr char jis_anchor[]="switch(this.state.layoutState){case 2:case 3:return this.RenderSteamItemsAndEmojiKeyboard()";
std::string anchor;
std::wstring target_path;
std::string adapter;
std::wstring parent(const std::wstring& p) {return p.substr(0,p.find_last_of(L"\\/"));}
bool read_file(const std::wstring& path,std::string& text) {
    HANDLE h=CreateFileW(path.c_str(),GENERIC_READ,FILE_SHARE_READ|FILE_SHARE_WRITE|FILE_SHARE_DELETE,
                         nullptr,OPEN_EXISTING,FILE_ATTRIBUTE_NORMAL,nullptr);
    if(h==INVALID_HANDLE_VALUE) return false;
    LARGE_INTEGER size{};bool ok=GetFileSizeEx(h,&size) && size.QuadPart>=0 && size.QuadPart<=32*1024*1024;
    if(ok) {
        text.resize(static_cast<size_t>(size.QuadPart));DWORD count=0;
        ok=ReadFile(h,text.data(),static_cast<DWORD>(text.size()),&count,nullptr) && count==text.size();
    }
    CloseHandle(h);return ok;
}
bool write_file(const std::wstring& path,const std::string& text) {
    const auto tmp=path+L".capsime.tmp";
    HANDLE h=CreateFileW(tmp.c_str(),GENERIC_WRITE,0,nullptr,CREATE_ALWAYS,FILE_ATTRIBUTE_NORMAL,nullptr);
    if(h==INVALID_HANDLE_VALUE) return false;
    DWORD count=0;bool ok=WriteFile(h,text.data(),static_cast<DWORD>(text.size()),&count,nullptr) && count==text.size();
    if(ok) ok=FlushFileBuffers(h)!=0;
    CloseHandle(h);
    if(ok) ok=MoveFileExW(tmp.c_str(),path.c_str(),MOVEFILE_REPLACE_EXISTING|MOVEFILE_WRITE_THROUGH)!=0;
    if(!ok) DeleteFileW(tmp.c_str());
    return ok;
}
bool exactly_once(const std::string& text,const std::string& needle) {
    const auto p=text.find(needle);
    return p!=std::string::npos && text.find(needle,p+needle.size())==std::string::npos;
}
}
#include "dashboard.h"
bool install_ui_patch(const std::wstring& dll_path,std::string& status) {
    wchar_t steam[32768]{};DWORD bytes=sizeof(steam);
    if(RegGetValueW(HKEY_CURRENT_USER,L"Software\\Valve\\Steam",L"SteamPath",RRF_RT_REG_SZ,
                    nullptr,steam,&bytes)!=ERROR_SUCCESS) {status="UI error: SteamPath registry value unavailable";return false;}
    const auto package=parent(parent(parent(dll_path)));
    target_path=std::wstring(steam)+L"\\steamui\\virtualkeyboard.js";
    const bool module = GetFileAttributesW(target_path.c_str()) == INVALID_FILE_ATTRIBUTES;
    anchor = module ? module_anchor : legacy_anchor;
    if (module) {
        const auto folder = parent(target_path) + L"\\";
        WIN32_FIND_DATAW entry{};
        HANDLE files = FindFirstFileW((folder + L"chunk~*.js").c_str(), &entry);
        unsigned matches = 0;
        if (files != INVALID_HANDLE_VALUE) {
            do {
                if (entry.nFileSizeHigh || entry.nFileSizeLow >= 2*1024*1024) continue;
                std::string candidate;
                if (read_file(folder + entry.cFileName, candidate) &&
                    candidate.find("TypeKeyInternal(e){let{strKey:t") != std::string::npos) {
                    target_path = folder + entry.cFileName;
                    ++matches;
                }
            } while (FindNextFileW(files, &entry));
            FindClose(files);
        }
        if (matches != 1) {status="UI error: no unique keyboard module";return false;}
    }
    if(!read_file(package+(module ? L"\\caps-module.js" : L"\\caps-adapter.js"),adapter) || adapter.find(marker)==std::string::npos || adapter.empty()) {
        status="UI error: missing or invalid caps-adapter.js";return false;
    }
    if(module && adapter.find("Desktop JIS protocol 4")!=std::string::npos) anchor=jis_anchor;
    std::string text;
    if(!read_file(target_path,text)) {status="UI error: cannot read virtualkeyboard.js";return false;}
    if(exactly_once(text,adapter+anchor) && (!module || exactly_once(text,std::string(status_prop)+props))) {status="UI adapter already installed";return true;}
    if (anchor==jis_anchor && !exactly_once(text,"render(){switch(this.state.layoutState){case 2:case 3:return this.RenderSteamItemsAndEmojiKeyboard()")) {
        status="UI error: unsupported render method";return false;
    }
    if (module) {
        for (const char* pattern : {props, "function Fn(e){let t=We()", "function Z(e)", "function vn(e)", "function Cn(e)", "u=X.s_keyToggleData[t];if(u)u===`CapsLock`"}) {
            if (!exactly_once(text,pattern) || text.find("capsImeStatus") != std::string::npos) {
                status="UI error: unsupported keyboard module";return false;
            }
        }
        text.insert(text.find(props),status_prop);
    }
    if(text.find("SteamVR Caps IME")!=std::string::npos || !exactly_once(text,anchor) ||
       (!module && text.find("var Rt=p(90759)")==std::string::npos) ||
       text.find("TypeKeyInternal(e){let{strKey:t")==std::string::npos) {
        status="UI error: unsupported Steam UI version; file left unchanged";return false;
    }
    const auto backups=package+L"\\backups";CreateDirectoryW(backups.c_str(),nullptr);
    const auto backup=backups+L"\\virtualkeyboard.js.native-"+std::to_wstring(GetTickCount64())+L".bak";
    if(!CopyFileW(target_path.c_str(),backup.c_str(),TRUE)) {status="UI error: backup failed; file left unchanged";return false;}
    text.insert(text.find(anchor),adapter);
    if(!write_file(target_path,text)) {status="UI error: cannot write virtualkeyboard.js";return false;}
    status="UI adapter installed for this SteamVR session";return true;
}
bool remove_ui_patch(std::string& status) {
    if(target_path.empty() || adapter.empty()) {status="UI adapter not installed";return true;}
    std::string text;
    if(!read_file(target_path,text)) {status="UI restore error: cannot read virtualkeyboard.js";return false;}
    if(text.find(marker)==std::string::npos) {status="UI adapter already absent";return true;}
    if(!exactly_once(text,adapter+anchor)) {status="UI restore error: adapter changed; file left unchanged";return false;}
    text.erase(text.find(adapter+anchor),adapter.size());
    if (anchor != legacy_anchor) {
        const std::string injected = std::string(status_prop)+props;
        if (!exactly_once(text,injected)) {status="UI restore error: changed keyboard props";return false;}
        text.erase(text.find(injected),sizeof(status_prop)-1);
    }
    if(!write_file(target_path,text)) {status="UI restore error: cannot write virtualkeyboard.js";return false;}
    status="UI adapter removed; original Caps behavior restored on disk";return true;
}
}
