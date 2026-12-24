// SPDX-License-Identifier: MIT
#pragma once
#include "log.hpp"
#include <windows.h>
#include <shellapi.h>
#include <tlhelp32.h>
#include <shlobj.h>
#include <vector>
#include <cwchar>

namespace app {
inline std::string utf8(std::wstring_view str) {
    if(str.empty()) return {};
    int size=WideCharToMultiByte(CP_UTF8,0,str.data(),static_cast<int>(str.size()),nullptr,0,nullptr,nullptr);
    std::string out(static_cast<size_t>(size),0);
    if (size) WideCharToMultiByte(CP_UTF8,0,str.data(),static_cast<int>(str.size()),out.data(),size,nullptr,nullptr);
    return out;
}
inline fs::path dataDir() {
    PWSTR raw=nullptr;
    if(FAILED(SHGetKnownFolderPath(FOLDERID_LocalAppData,KF_FLAG_CREATE,nullptr,&raw))) return {};
    fs::path result(raw);
    CoTaskMemFree(raw);
    return result/L"FufuLite";
}
inline bool cn(const std::wstring& name) {return _wcsicmp(name.c_str(),L"YuanShen.exe")==0;}
inline bool gameName(const std::wstring& name) {
    return cn(name) || _wcsicmp(name.c_str(),L"GenshinImpact.exe")==0;
}
inline fs::path tidy(std::wstring s) {
    auto first=s.find_first_not_of(L" \r\t\n\"");
    if(first==s.npos) return {};
    s=s.substr(first,s.find_last_not_of(L" \r\t\n\"")-first+1);
    return fs::path(s).lexically_normal();
}
inline bool valid(const fs::path& p) {
    std::error_code error;
    DWORD type=0;
    return p.is_absolute() && p.native().size()>3 && p.native()[1]==L':' &&
        gameName(p.filename().wstring()) && fs::is_regular_file(p,error) &&
        GetBinaryTypeW(p.c_str(),&type) && type==SCS_64BIT_BINARY;
}
inline bool alreadyRunning() {
    HANDLE snap=CreateToolhelp32Snapshot(TH32CS_SNAPPROCESS,0);
    if(snap==INVALID_HANDLE_VALUE) return false;
    PROCESSENTRY32W item{};
    item.dwSize=sizeof item;
    bool found=false;
    if(Process32FirstW(snap,&item)) do {
        if(gameName(item.szExeFile)) {found=true; break;}
    } while(Process32NextW(snap,&item));
    CloseHandle(snap);
    return found;
}
inline auto gameVersion(const fs::path& p) -> std::wstring {
    wchar_t data[48]{};
    GetPrivateProfileStringW(L"General",L"game_version",L"",data,48,(p.parent_path()/L"config.ini").c_str());
    std::wstring v(data);
    if(v.empty() || v.size()>24 || v.find_first_not_of(L"0123456789.")!=v.npos) return L"";
    return v;
}
inline std::uint64_t ticks(FILETIME t) {
    return (static_cast<std::uint64_t>(t.dwHighDateTime)<<32)|t.dwLowDateTime;
}
struct Game {
    HANDLE handle=nullptr;
    Session id;
    ULONGLONG started=0;
    Game()=default;
    Game(const Game&)=delete;
    void close(){ if(handle) CloseHandle(handle); handle=nullptr; }
    ~Game(){close();}
    DWORD start(HWND win,const fs::path& p) {
        if(handle) return ERROR_ALREADY_EXISTS;
        if(!valid(p)) return ERROR_BAD_EXE_FORMAT;
        const auto folder=p.parent_path();
        SHELLEXECUTEINFOW si{};
        si.cbSize=sizeof si;
        si.fMask=SEE_MASK_NOCLOSEPROCESS|SEE_MASK_NOASYNC|SEE_MASK_FLAG_NO_UI;
        si.hwnd=win; si.lpVerb=L"open"; si.lpFile=p.c_str(); si.lpDirectory=folder.c_str();
        si.nShow=SW_SHOWNORMAL;
        if (!ShellExecuteExW(&si)) {
            auto e=GetLastError();
            return e?e:ERROR_GEN_FAILURE;
        }
        handle=si.hProcess;
        started=GetTickCount64();
        id={0,0,p.filename().wstring()};
        if(handle) {
            id.pid=GetProcessId(handle);
            FILETIME creation{},exit{},kernel{},user{};
            if(GetProcessTimes(handle,&creation,&exit,&kernel,&user)) id.born=ticks(creation);
        }
        return ERROR_SUCCESS;
    }
};
constexpr auto pathKey=L"Software\\FufuLite";
inline std::wstring readSelection(DWORD& flags) {
    DWORD bytes=sizeof flags;
    if(RegGetValueW(HKEY_CURRENT_USER,pathKey,L"Graphics",RRF_RT_REG_DWORD,nullptr,&flags,&bytes)!=ERROR_SUCCESS)
        flags=0;
    std::wstring p(32768,L'\0');
    bytes=static_cast<DWORD>(p.size()*sizeof(wchar_t));
    if(RegGetValueW(HKEY_CURRENT_USER,pathKey,L"GamePath",RRF_RT_REG_SZ,nullptr,p.data(),&bytes)!=ERROR_SUCCESS)
        return {};
    p.resize(wcslen(p.c_str()));
    return p;
}
inline bool remember(const fs::path& p,DWORD flags) {
    return RegSetKeyValueW(HKEY_CURRENT_USER,pathKey,L"GamePath",REG_SZ,p.c_str(),
               static_cast<DWORD>((p.native().size()+1)*sizeof(wchar_t)))==ERROR_SUCCESS &&
           RegSetKeyValueW(HKEY_CURRENT_USER,pathKey,L"Graphics",REG_DWORD,&flags,sizeof flags)==ERROR_SUCCESS;
}
}
