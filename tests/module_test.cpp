#define WIN32_LEAN_AND_MEAN
#define NOMINMAX
#include <windows.h>
#include <cassert>
#include <iostream>
#include <filesystem>
static std::wstring root;
static LONG testRegistry(HKEY,LPCWSTR,LPCWSTR,DWORD,LPDWORD,void* data,LPDWORD bytes) {
    if(root.size()*2+2>*bytes) return ERROR_MORE_DATA;
    wcscpy(static_cast<wchar_t*>(data),root.c_str());
    return ERROR_SUCCESS;
}
#undef NOMINMAX
#define RegGetValueW testRegistry
#include "../src/ui_patch.cpp"
int wmain(int argc,wchar_t** argv) {
    assert(argc==3);
    namespace fs=std::filesystem;
    root=fs::absolute(L"work").wstring()+L"\\mockSteam";
    fs::create_directories(root+L"\\steamui");
    auto path=root+L"\\steamui\\chunk~mock.js";
    fs::copy_file(argv[1],path,fs::copy_options::overwrite_existing);
    std::string status;
    if(!capsime::install_ui_patch(fs::absolute(argv[2]).wstring(),status)) {
        std::cerr<<status<<std::endl;return 1;
    }
    fs::copy_file(path,L"work/check.mjs",fs::copy_options::overwrite_existing);
    assert(capsime::remove_ui_patch(status));
    std::string a,b;
    assert(capsime::read_file(argv[1],a) && capsime::read_file(path,b) && a==b);
    std::cout<<"PASS: module patched and restored byte for byte\n";
    return 0;
}
