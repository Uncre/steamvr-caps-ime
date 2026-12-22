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
    assert(argc==3 || argc==4);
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
    if(argc==4) {
        auto dashboard=root+L"\\resources\\webinterface\\dashboard";
        fs::create_directories(dashboard);
        auto chunk=dashboard+L"\\chunk~keyboard.js";
        fs::copy_file(argv[3],chunk,fs::copy_options::overwrite_existing);
        auto server=root+L"\\bin\\win64\\vrserver.exe";
        assert(capsime::install_dashboard(server,fs::absolute(argv[2]).wstring(),status));
        fs::copy_file(chunk,L"work/dashboard.js",fs::copy_options::overwrite_existing);
        assert(capsime::remove_dashboard());
        assert(capsime::read_file(argv[3],a) && capsime::read_file(chunk,b) && a==b);
        std::cout<<"PASS: dashboard geometry applied and restored byte for byte\n";
    }
    return 0;
}
