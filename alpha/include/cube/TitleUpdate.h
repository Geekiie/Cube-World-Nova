#pragma once
#include <windows.h>
#include <winhttp.h>
#include <algorithm>
#include <atomic>
#include <cmath>
#include <filesystem>
#include <fstream>
#include <iterator>
#include <string>
#include <string_view>
#pragma comment(lib, "winhttp.lib")

namespace cube::title_update {
// The GitHub installer and the dev installer write different first lines but
// both record the build time, which changes even when the release name doesn't.
inline bool timestamp(std::string_view text) {
    if(text.size()!=19)return false;
    constexpr char pattern[]="dddd-dd-dd dd:dd:dd";
    for(size_t i=0;i<text.size();++i) {
        if(pattern[i]=='d' ? text[i]<'0' || text[i]>'9' : text[i]!=pattern[i])return false;
    }
    auto two=[&](int i){return WORD(10*(text[i]-'0')+text[i+1]-'0');};
    SYSTEMTIME t{};
    t.wYear=WORD(100*two(0)+two(2)); t.wMonth=two(5); t.wDay=two(8);
    t.wHour=two(11); t.wMinute=two(14); t.wSecond=two(17);
    FILETIME file{};
    return SystemTimeToFileTime(&t,&file)!=FALSE;
}
inline std::string_view field(std::string_view header,std::string_view key) {
    const auto p=header.find(key);
    if(p==header.npos)return {};
    const auto colon=header.find_first_not_of(" \t\r\n",p+key.size());
    if(colon==header.npos || header[colon]!=':')return {};
    const auto begin=header.find_first_not_of(" \t\r\n",colon+1);
    if(begin==header.npos || header[begin]!='"')return {};
    const auto end=header.find('"',begin+1);
    return end==header.npos ? std::string_view{} : header.substr(begin+1,end-begin-1);
}
inline bool newer(std::string_view line,std::string_view manifest) {
    auto pos=line.rfind(" dev build ");
    if(pos!=line.npos)pos+=11;
    else {
        pos=line.rfind(", built ");
        if(pos==line.npos)return false;
        pos+=8;
    }
    auto local=line.substr(pos,19);
    auto remote=field(manifest,"\"built\"");
    auto fingerprint=field(manifest,"\"fingerprint\"");
    return timestamp(local) && timestamp(remote) && remote>local &&
        fingerprint.size()==64 && fingerprint.find_first_not_of("0123456789abcdef")==fingerprint.npos;
}

struct Request {
    HINTERNET handle;
    explicit Request(HINTERNET h):handle(h){}
    Request(const Request&)=delete;
    Request &operator=(const Request&)=delete;
    ~Request(){if(handle)WinHttpCloseHandle(handle);}
};
// Only the published manifest header matters. Limit reads even if the CDN
// responds with the entire package index. The updater rechecks on click.
inline std::string publishedHeader() {
    Request session(WinHttpOpen(L"Cube-World-Nova-Title/1",WINHTTP_ACCESS_TYPE_AUTOMATIC_PROXY,
                                WINHTTP_NO_PROXY_NAME,WINHTTP_NO_PROXY_BYPASS,0));
    if(!session.handle || !WinHttpSetTimeouts(session.handle,3500,3500,3500,5000))return {};
    Request host(WinHttpConnect(session.handle,L"raw.githubusercontent.com",INTERNET_DEFAULT_HTTPS_PORT,0));
    if(!host.handle)return {};
    Request get(WinHttpOpenRequest(host.handle,L"GET",L"/Geekiie/Cube-World-Nova/main/nova/prebuilt/manifest.json",
                                  nullptr,WINHTTP_NO_REFERER,WINHTTP_DEFAULT_ACCEPT_TYPES,WINHTTP_FLAG_SECURE));
    if(!get.handle)return {};
    DWORD redirects=WINHTTP_OPTION_REDIRECT_POLICY_NEVER;
    if(!WinHttpSetOption(get.handle,WINHTTP_OPTION_REDIRECT_POLICY,&redirects,sizeof(redirects)) ||
       !WinHttpSendRequest(get.handle,L"Range: bytes=0-4095\r\nAccept-Encoding: identity\r\n",DWORD(-1),
                           WINHTTP_NO_REQUEST_DATA,0,0,0) || !WinHttpReceiveResponse(get.handle,nullptr))return {};
    DWORD code=0, bytes=sizeof(code);
    if(!WinHttpQueryHeaders(get.handle,WINHTTP_QUERY_STATUS_CODE|WINHTTP_QUERY_FLAG_NUMBER,
          WINHTTP_HEADER_NAME_BY_INDEX,&code,&bytes,WINHTTP_NO_HEADER_INDEX) || (code!=200 && code!=206))return {};
    char buf[4096];
    DWORD n=0,read=0;
    while(n<sizeof(buf)) {
        if(!WinHttpReadData(get.handle,buf+n,DWORD(sizeof(buf)-n),&read))return {};
        if(!read)break;
        n+=read;
    }
    return std::string(buf,n);
}
inline std::filesystem::path folder() {
    std::wstring path(32768,L'\0');
    DWORD n=GetModuleFileNameW(nullptr,path.data(),DWORD(path.size()));
    if(!n || n>=path.size())return {};
    path.resize(n);
    return std::filesystem::path(path).parent_path();
}
// The original self-updater deliberately skips its own running file. Its
// manifest still verifies the copy under nova/bin. Adopt it between updates.
inline void refreshUpdater(const std::filesystem::path &home) {
    const auto payload=home/L"nova/bin/UpdateNova.payload";
    const auto target=home/L"Update Nova.exe";
    std::ifstream newer(payload,std::ios::binary), current(target,std::ios::binary);
    if(!newer)return;
    if(current && std::equal(std::istreambuf_iterator<char>(newer),std::istreambuf_iterator<char>(),
                             std::istreambuf_iterator<char>(current),std::istreambuf_iterator<char>()))return;
    newer.close(); current.close();
    const auto tmp=home/(L".nova-updater-"+std::to_wstring(GetCurrentProcessId())+L".tmp");
    if(CopyFileW(payload.c_str(),tmp.c_str(),TRUE) &&
       !MoveFileExW(tmp.c_str(),target.c_str(),MOVEFILE_REPLACE_EXISTING|MOVEFILE_WRITE_THROUGH))
        DeleteFileW(tmp.c_str());
}
inline std::atomic<bool> available{false};
inline DWORD WINAPI check(void*) {
    try {
        const auto home=folder();
        if(home.empty())return 0;
        refreshUpdater(home);
        std::ifstream stamp(home/L"NOVA-VERSION.txt");
        std::string line;
        if(std::getline(stamp,line))available.store(newer(line,publishedHeader()));
    } catch(...) {} // A missing file or offline PC must never block the menu.
    return 0;
}
inline void start() {
    static const BOOL queued=QueueUserWorkItem(check,nullptr,WT_EXECUTELONGFUNCTION);
    (void)queued;
}
inline bool launch() {
    try {
        const auto home=folder();
        if(home.empty())return false;
        const auto exe=home/L"Update Nova.exe";
        STARTUPINFOW si{};
        si.cb=sizeof(si);
        PROCESS_INFORMATION child{};
        std::wstring command=L"\""+exe.wstring()+L"\" --return-to-game";
        if(!CreateProcessW(exe.c_str(),command.data(),nullptr,nullptr,FALSE,CREATE_NEW_CONSOLE,
                           nullptr,home.c_str(),&si,&child))return false;
        CloseHandle(child.hThread);
        CloseHandle(child.hProcess);
        return true;
    } catch(...) { return false; }
}

struct Placement {
    float x,y,w,h,scale;
    bool contains(float px,float py)const {return px>=x && px<x+w && py>=y && py<y+h;}
};
inline Placement place(int width,int height,float scale) {
    // Reserve the space occupied by the middle column, even at 640 x 480.
    const float room=(width-256.f*scale)*.5f;
    const float k=(std::max)(0.f,(std::min)(scale,room/220.f));
    const float margin=std::floor(18.f*k), h=std::floor(38.f*k);
    return {margin,height-margin-h,std::floor(184.f*k),h,k};
}
}
