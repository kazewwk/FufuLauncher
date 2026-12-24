// SPDX-License-Identifier: MIT
#pragma once
#include <charconv>
#include <chrono>
#include <cstdint>
#include <ctime>
#include <filesystem>
#include <fstream>
#include <iomanip>
#include <sstream>
#include <string>
#include <string_view>
#include <optional>

namespace app {
namespace fs = std::filesystem;
inline std::string hex(std::uint32_t v) {
    std::ostringstream out;
    out<<"0x"<<std::hex<<std::uppercase<<std::setfill('0')<<std::setw(8)<<v;
    return out.str();
}
inline std::optional<std::uint64_t> from_hex(std::string_view s) {
    if(s.substr(0,2)=="0x" || s.substr(0,2)=="0X") s.remove_prefix(2);
    if(s.empty()) return {};
    std::uint64_t n{};
    auto end=s.data()+s.size();
    auto r=std::from_chars(s.data(),end,n,16);
    if (r.ptr!=end || r.ec!=std::errc{}) return {};
    return n;
}
struct Session {
    std::uint32_t pid{};
    std::uint64_t born{};
    std::wstring name;
};
inline bool matches(const Session& game,std::uint64_t pid,std::uint64_t born,std::wstring_view name) {
    if (!game.pid || !game.born || game.pid!=pid || game.born!=born || game.name.size()!=name.size()) return false;
    auto lower=[](wchar_t c){return c>=L'A' && c<=L'Z' ? c+32 : int(c);};
    for (size_t i=0;i<name.size();i++) if (lower(name[i])!=lower(game.name[i])) return false;
    return !name.empty();
}
inline std::string clean(std::string s) {
    if (s.size()>1024) s.resize(1024);
    for(auto& c:s) if(static_cast<unsigned char>(c)<32) c=' ';
    return s;
}
inline std::string utc() {
    auto now=std::chrono::system_clock::now();
    auto epoch=std::chrono::system_clock::to_time_t(now);
    std::tm t{};
#ifdef _WIN32
    gmtime_s(&t,&epoch);
#else
    gmtime_r(&epoch,&t);
#endif
    std::ostringstream out;
    out<<std::put_time(&t,"%Y-%m-%dT%H:%M:%SZ");
    return out.str();
}
// Only the 20 reserved file names are managed, newest first.
// Rotation is performed before the next append. Never follow a log symlink.
class Log {
public:
    static constexpr std::uintmax_t limit=200ull*1024*1024;
    static constexpr unsigned count=20;
    explicit Log(fs::path directory,std::uintmax_t total=limit):dir(std::move(directory)),part(total/count){}
    fs::path slot(unsigned i) const {
        return dir/(i==0 ? "FufuLite.log" : "FufuLite."+std::to_string(i)+".log");
    }
    bool write(std::string message) const noexcept {
        try {
            if(!part || dir.empty()) return false;
            fs::create_directories(dir);
            if(fs::is_symlink(dir)) return false;
            std::string line=utc()+" "+clean(std::move(message))+"\n";
            if(line.size()>part) return false;
            for(unsigned i=0;i<count;i++) {
                const auto p=slot(i);
                const auto st=fs::symlink_status(p);
                if(!fs::exists(st)) continue;
                if(!fs::is_regular_file(st) || fs::hard_link_count(p)!=1) return false;
                if(fs::file_size(p)>part) fs::remove(p);
            }
            if(fs::exists(slot(0)) && fs::file_size(slot(0))+line.size()>part) {
                fs::remove(slot(count-1));
                for(unsigned i=count-1;i>0;--i)
                    if(fs::exists(slot(i-1))) fs::rename(slot(i-1),slot(i));
            }
            std::ofstream out(slot(0),std::ios::binary|std::ios::app);
            out<<line;
            out.close();
            return bool(out);
        } catch (...) {return false;}
    }
private:
    fs::path dir;
    std::uintmax_t part;
};
}
