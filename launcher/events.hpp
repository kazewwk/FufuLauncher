// SPDX-License-Identifier: MIT
#pragma once
#include "log.hpp"
#include <windows.h>
#include <winevt.h>
#include <vector>
#include <limits>

namespace app {
struct EventHandle {
    EVT_HANDLE h=nullptr;
    explicit EventHandle(EVT_HANDLE handle):h(handle){}
    ~EventHandle(){if(h) EvtClose(h);}
    EventHandle(const EventHandle&)=delete;
};
struct Fault { std::wstring module; std::uint32_t code; };
inline std::optional<std::uint64_t> number(const EVT_VARIANT& val) {
    switch(val.Type) {
    case EvtVarTypeHexInt32: case EvtVarTypeUInt32: return val.UInt32Val;
    case EvtVarTypeHexInt64: case EvtVarTypeUInt64: return val.UInt64Val;
    case EvtVarTypeFileTime: return val.FileTimeVal;
    case EvtVarTypeString: {
        if(!val.StringVal) return {};
        std::wstring_view text(val.StringVal);
        if(text.size()>18) return {};
        std::string digits;
        for(auto c:text) {
            if(c>127) return {};
            digits.push_back(static_cast<char>(c));
        }
        return from_hex(digits);
    }
    default: return {};
    }
}
inline std::wstring textField(const EVT_VARIANT& v) {
    return v.Type==EvtVarTypeString && v.StringVal ? v.StringVal : L"";
}
inline std::optional<Fault> parseFault(const Session& game,const EVT_VARIANT* v,DWORD count) {
    // Application Error 1000 data: the faulting PID is not the System/Execution PID.
    if(!v || count<10) return {};
    auto pid=number(v[8]), born=number(v[9]), code=number(v[6]);
    if(!pid || !born || !code || *code>UINT32_MAX ||
        !matches(game,*pid,*born,textField(v[0]))) return {};
    auto module=textField(v[3]);
    auto slash=module.find_last_of(L"\\/");
    if (slash!=std::wstring::npos) module.erase(0,slash+1);
    if (module.empty() || module.size()>180) module=L"unknown";
    for(auto& c:module) if(c<32) c=L'?';
    return Fault{module,static_cast<std::uint32_t>(*code)};
}
inline std::optional<Fault> findFault(const Session& game,DWORD& error) {
    error=0;
    if(!game.pid || !game.born) {error=ERROR_INVALID_DATA; return {};}
    auto query=L"*[System[Provider[@Name='Application Error'] and EventID=1000 and TimeCreated[timediff(@SystemTime) <= 120000]]]";
    EventHandle log(EvtQuery(nullptr,L"Application",query,EvtQueryChannelPath|EvtQueryReverseDirection));
    if(!log.h){error=GetLastError();return {};}
    EventHandle ctx(EvtCreateRenderContext(0,nullptr,EvtRenderContextUser));
    if(!ctx.h){error=GetLastError();return {};}
    for(unsigned n=0;n<64;++n) {
        EVT_HANDLE raw=nullptr;
        DWORD got=0;
        if(!EvtNext(log.h,1,&raw,100,0,&got)) {
            auto e=GetLastError();
            if(e!=ERROR_NO_MORE_ITEMS) error=e;
            break;
        }
        EventHandle event(raw);
        DWORD bytes=0,items=0;
        if(!EvtRender(ctx.h,event.h,EvtRenderEventValues,0,nullptr,&bytes,&items)
                && GetLastError()!=ERROR_INSUFFICIENT_BUFFER) continue;
        if(!bytes || bytes>256*1024) continue;
        std::vector<EVT_VARIANT> buf((bytes+sizeof(EVT_VARIANT)-1)/sizeof(EVT_VARIANT));
        if(!EvtRender(ctx.h,event.h,EvtRenderEventValues,bytes,buf.data(),&bytes,&items)) continue;
        auto result=parseFault(game,buf.data(),items);
        if (result) return result;
    }
    return {};
}
}
