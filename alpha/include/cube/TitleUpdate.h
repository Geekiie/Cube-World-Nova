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
inline bool digest(std::string_view value) {
    return value.size()==64 && value.find_first_not_of("0123456789abcdef")==value.npos;
}
inline bool version(std::string_view text) {
    return !text.empty() && text.size()<=24 && text.front()>='0' && text.front()<='9' &&
        text.find_first_not_of("0123456789abcdefghijklmnopqrstuvwxyzABCDEFGHIJKLMNOPQRSTUVWXYZ.-+")==text.npos;
}
struct Installed {
    std::string number,built,fingerprint;
    std::wstring label;
};
// Prefer the installer's receipt. A development tree may only have the
// build record. The launcher digest can differ after a player enables mods.
inline Installed identify(std::string_view stamp,std::string_view build={},
                          std::string_view pack={},std::string_view active={}) {
    Installed info;
    const auto line=stamp.substr(0,stamp.find_first_of("\r\n"));
    auto marker=line.rfind(" dev build ");
    size_t skip=11;
    if(marker==line.npos) {marker=line.rfind(", built ");skip=8;}
    if(marker!=line.npos) {
        const auto name=line.substr(0,marker);
        const auto at=name.find_last_of(" \t");
        const auto suffix=name.substr(at==name.npos?0:at+1);
        if(version(suffix))info.number=suffix;
        const auto time=line.substr(marker+skip,19);
        if(timestamp(time))info.built=time;
    }
    if(info.number.empty()) {
        auto number=field(build,"\"version\"");
        if(version(number))info.number=number;
    }
    if(info.built.empty()) {
        auto built=field(build,"\"built\"");
        if(timestamp(built))info.built=built;
    }
    constexpr std::string_view key="multiplayer fingerprint ";
    const auto pos=stamp.rfind(key);
    if(pos!=stamp.npos) {
        const auto value=stamp.substr(pos+key.size());
        auto token=value.substr(0,value.find_first_of("\r\n"));
        if(digest(token))info.fingerprint=token;
    }
    pack=pack.substr(0,pack.find_first_of("\r\n"));
    if(info.fingerprint.empty() && digest(pack))info.fingerprint=pack;
    if(info.fingerprint.empty() && digest(active))info.fingerprint=active;
    info.label=L"Nova";
    if(!info.number.empty()) {
        info.label+=L" ";
        info.label.append(info.number.begin(),info.number.end());
    }
    // Releases can share a number. Show the same prefix the player can
    // compare against the installed pack, even with the network offline.
    if(!info.fingerprint.empty()) {
        info.label+=L" \u00b7 ";
        info.label.append(info.fingerprint.begin(),info.fingerprint.begin()+7);
    } else if(info.number.empty() && !info.built.empty()) {
        info.label+=L" ";
        info.label.append(info.built.begin(),info.built.begin()+10);
    }
    return info;
}
inline bool newer(const Installed &info,std::string_view manifest) {
    const auto remote=field(manifest,"\"built\"");
    const auto fingerprint=field(manifest,"\"fingerprint\"");
    if(!timestamp(info.built)||!timestamp(remote)||!digest(fingerprint))return false;
    return remote>info.built || (remote==info.built && !info.fingerprint.empty() && fingerprint!=info.fingerprint);
}
inline bool newer(std::string_view stamp,std::string_view manifest) {
    return newer(identify(stamp),manifest);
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
inline std::string header(const std::filesystem::path &path) {
    std::ifstream input(path,std::ios::binary);
    if(!input)return {};
    char data[4096];
    input.read(data,sizeof(data));
    return std::string(data,size_t(input.gcount()));
}
inline const Installed &installed(std::string_view active={}) {
    // Resolved once at menu construction, before queuing the network job.
    static const Installed info=[active] {
        try {
            const auto home=folder();
            if(!home.empty())
                return identify(header(home/L"NOVA-VERSION.txt"),header(home/L"nova/live-build.json"),
                                header(home/L"PACK-FINGERPRINT.txt"),active);
        } catch(...) {}
        return identify({},{},{},active);
    }();
    return info;
}
inline bool localOnly() {
    return GetEnvironmentVariableW(L"NOVA_LOOPBACK_ONLY",nullptr,0)>0;
}
inline bool proof() {
    static const bool enabled=localOnly() && GetEnvironmentVariableW(L"NOVA_TITLE_PROOF",nullptr,0)>0 &&
        GetEnvironmentVariableW(L"NOVA_PLAYTEST_UI",nullptr,0)>0 && GetFileAttributesW(L".vigil-qa")!=INVALID_FILE_ATTRIBUTES;
    return enabled;
}
inline std::atomic<bool> available{false},checked{false};
inline DWORD WINAPI check(void*) {
    try {
        const auto home=folder();
        if(!home.empty()) {
            if(localOnly()) {
                if(proof())available.store(newer(installed(),header(home/L".title-manifest.json")));
            } else {
                refreshUpdater(home);
                if(!installed().built.empty() && (std::filesystem::exists(home/L"NOVA-VERSION.txt") ||
                    std::filesystem::exists(home/L"Update Nova.exe")))
                    available.store(newer(installed(),publishedHeader()));
            }
        }
    } catch(...) {} // A missing file or offline PC must never block the menu.
    checked.store(true);
    return 0;
}
inline void start(std::string_view active={}) {
    (void)installed(active);
    static const BOOL queued=QueueUserWorkItem(check,nullptr,WT_EXECUTELONGFUNCTION);
    (void)queued;
}
inline bool launch() {
    if(localOnly())return false;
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
    float x,y,w,h,scale,baseline;
    bool contains(float px,float py)const {return px>=x && px<x+w && py>=y && py<y+h;}
};
inline Placement place(int width,int height,float scale) {
    // Reserve the space occupied by the middle column, even at 640 x 480.
    const float room=(width-256.f*scale)*.5f;
    // Reserve a 216 unit caption and button, 18 units left and at least
    // 10 units on the right before the nearest edge of the center menu.
    const float k=(std::max)(0.f,(std::min)((std::max)(.8f,scale),room/244.f));
    const float margin=std::floor(18.f*k), h=std::floor(38.f*k);
    const float baseline=height-margin;
    return {margin,baseline-std::floor(28.f*k)-h,std::floor(216.f*k),h,k,baseline};
}
}
