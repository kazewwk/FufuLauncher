// SPDX-License-Identifier: MIT
#pragma once
#include <windows.h>
#include "preferences.hpp"

namespace app {
class DisplayPrefs {
    HKEY key=nullptr;
    static constexpr auto name=L"GENERAL_DATA_h2389025596";
    std::string before,after;
    bool changed=false;
    std::optional<std::string> read() const {
        DWORD size=0, type=0;
        if (!key || RegQueryValueExW(key,name,nullptr,&type,nullptr,&size)!=ERROR_SUCCESS ||
            type!=REG_BINARY || size==0 || size>4*1024*1024) return {};
        std::string data(size,'\0');
        if (RegQueryValueExW(key,name,nullptr,&type,reinterpret_cast<BYTE*>(data.data()),&size)!=ERROR_SUCCESS ||
            type!=REG_BINARY || size!=data.size()) return {};
        return data;
    }
    bool put(const std::string& data) const {
        return RegSetValueExW(key,name,0,REG_BINARY,reinterpret_cast<const BYTE*>(data.data()),
                              static_cast<DWORD>(data.size()))==ERROR_SUCCESS;
    }
public:
    enum Result {unchanged,applied,unavailable,unsupported,conflict,failed};
    DisplayPrefs()=default;
    DisplayPrefs(const DisplayPrefs&)=delete;
    ~DisplayPrefs(){ if(key) RegCloseKey(key); }
    Result apply(bool cn,Choices opt) {
        if(!opt.raise60 && !opt.fogOff) return unchanged;
        auto path=cn?L"Software\\miHoYo\\原神":L"Software\\miHoYo\\Genshin Impact";
        if(RegOpenKeyExW(HKEY_CURRENT_USER,path,0,KEY_QUERY_VALUE|KEY_SET_VALUE,&key)!=ERROR_SUCCESS)
            return unavailable;
        auto stored=read();
        if(!stored) return unavailable;
        auto next=graphics(*stored,opt);
        if(!next) return unsupported;
        if (*stored==*next) return unchanged;
        before=*stored; after=*next;
        if(read()!=stored) return conflict;
        if(!put(after)) return failed;
        changed=true;
        return applied;
    }
    bool rollback() {
        if(!changed) return true;
        return read()==after && put(before);
    }
};
}
