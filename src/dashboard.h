// Included inside ui_patch.cpp so both patches use the same atomic file writer.
namespace {
constexpr char layout_pattern[]="i=d.SW.isVRGamepadUI,s=!!d.SW.m_sKeyboardOverlayKey,l=!!(d.SW.m_nKeyboardFlags&a.QRg.Minimal),u=i?2:1.5,m=i?{y:-.33,z:.15}:{y:-.25,z:.15},p=i?l?{y:-.66,z:.01}:{y:-.76,z:.01}:l?{y:-.77,z:.05}:{y:-.91,z:.05}";
constexpr char layout_mid[]=";return o.createElement(a.dLy,{translation:m},o.createElement(a.dLy,{scale:";
constexpr char layout_end[]="{y:u,x:u}},o.createElement(a.HWh,{mountedId:";
constexpr char layout_setup[]=R"JS(,capsImeWide=/^(system\.desktop(\.\d+)?|valve\.steam\.gamepadui\.(main|mainmenu|bar|barpopup|frame\.menu)(\.\d+)?|steam\.overlay\.\d+|co\.raphii\.oyasumivr:MainDashboard)$/.test(d.SW.m_sKeyboardOverlayKey||"");if(capsImeWide){m.y-=.10;p.y-=.24})JS";
// The dashboard origin can read one boolean. It cannot post keys.
constexpr char layout_handle[]=R"JS(;const[capsPad,capsSetPad]=o.useState(false);o.useEffect(()=>{if(!capsImeWide)return;let live=true,timer,ws;const connect=()=>{ws=new WebSocket("ws://localhost:27391/pad");ws.onmessage=e=>{if(live)capsSetPad(e.data==="1")};ws.onclose=()=>{if(live){capsSetPad(false);timer=setTimeout(connect,1000)}}};connect();return()=>{live=false;clearTimeout(timer);ws.close()}},[capsImeWide]);if(capsImeWide)p.x=capsPad?0:-u*1.30*0.09375)JS";
constexpr char layout_scale[]="capsImeWide?{y:u*1.15,x:u*1.30}:";
std::wstring dashboard_path;
std::string dashboard_layout(bool patched) {
    return std::string(layout_pattern)+(patched?layout_setup:"")+(patched?layout_handle:"")+layout_mid+(patched?layout_scale:"")+layout_end;
}
}
bool install_dashboard(const std::wstring& server,const std::wstring& dll,std::string& status) {
    dashboard_path.clear();
    if(anchor!=jis_anchor || _wcsicmp(server.substr(server.find_last_of(L"\\/")+1).c_str(),L"vrserver.exe")) return false;
    const auto folder=parent(parent(parent(server)))+L"\\resources\\webinterface\\dashboard\\";
    WIN32_FIND_DATAW entry{};
    HANDLE files=FindFirstFileW((folder+L"chunk~*.js").c_str(),&entry);
    if(files==INVALID_HANDLE_VALUE) {status="dashboard unavailable";return false;}
    const auto original=dashboard_layout(false), replacement=dashboard_layout(true);
    unsigned matches=0;
    std::wstring path;
    do {
        if(entry.nFileSizeHigh || entry.nFileSizeLow>=4*1024*1024) continue;
        std::string candidate;
        if(read_file(folder+entry.cFileName,candidate) && candidate.find(layout_pattern)!=std::string::npos) {
            path=folder+entry.cFileName;
            ++matches;
        }
    } while(FindNextFileW(files,&entry));
    FindClose(files);
    std::string data;
    status="dashboard layout unsupported; using original dimensions";
    if(matches!=1 || !read_file(path,data) || !exactly_once(data,layout_pattern)) return false;
    if(!exactly_once(data,replacement)) {
        if(!exactly_once(data,original) || data.find("capsImeWide")!=std::string::npos) return false;
        const auto backup=parent(parent(parent(dll)))+L"\\backups\\dashboard-"+std::to_wstring(GetTickCount64())+L".bak";
        data.replace(data.find(original),original.size(),replacement);
        status="dashboard update failed; using original dimensions";
        if(!CopyFileW(path.c_str(),backup.c_str(),TRUE) || !write_file(path,data)) return false;
    }
    dashboard_path=path;
    status="dashboard JIS layout applied";
    return true;
}
bool remove_dashboard() {
    if(dashboard_path.empty()) return true;
    std::string data;
    if(!read_file(dashboard_path,data)) return false;
    const auto replacement=dashboard_layout(true);
    if(data.find("capsImeWide")==std::string::npos) return true;
    if(!exactly_once(data,replacement)) return false;
    data.replace(data.find(replacement),replacement.size(),dashboard_layout(false));
    return write_file(dashboard_path,data);
}
