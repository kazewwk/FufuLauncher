// SPDX-License-Identifier: MIT
#pragma once
#include <array>
#include <charconv>
#include <cstdint>
#include <optional>
#include <string>
#include <string_view>
#include <system_error>

namespace lite {
struct Settings {
    bool enable_fps_override = false;
    int selected_fps = 120;
    bool disable_fog = false;
    bool active() const { return enable_fps_override || disable_fog; }
};
constexpr std::string_view version = "7.3.*";
constexpr int min_fps = 1, max_fps = 1000;

inline std::string_view trim(std::string_view s) {
    constexpr auto ws = " \r\t";
    auto first = s.find_first_not_of(ws);
    if (first == s.npos) return {};
    return s.substr(first, s.find_last_not_of(ws) - first + 1);
}
inline std::optional<int> fps(std::string_view value) {
    value = trim(value);
    if (value.empty()) return {};
    int n = 0;
    auto end = value.data() + value.size();
    auto result = std::from_chars(value.data(), end, n);
    if (result.ec != std::errc{} || result.ptr != end || n < min_fps || n > max_fps) return {};
    return n;
}

// Reject incomplete, duplicate and foreign settings. Never interpret a game INI as ours.
inline std::optional<Settings> parse(std::string_view text) {
    if (text.empty() || text.size()>16384 || text.find('\0')!=text.npos) return {};
    if (text.substr(0,3) == "\xEF\xBB\xBF") text.remove_prefix(3);
    constexpr std::array<std::string_view,4> names{"General","FpsUnlock","TargetFps","DisableFog"};
    unsigned sections=0, keys=0;
    int section=-1;
    Settings out;
    while (!text.empty()) {
        auto pos=text.find('\n');
        auto line=trim(text.substr(0,pos));
        text.remove_prefix(pos==text.npos ? text.size() : pos+1);
        if (line.empty() || line.front()==';' || line.front()=='#') continue;
        if (line.front()=='[' && line.back()==']') {
            auto name=trim(line.substr(1,line.size()-2));
            section=-1;
            for (int i=0;i<4;++i) if (name==names[i]) section=i;
            if (section<0 || (sections & (1u<<section))) return {};
            sections |= 1u<<section;
            continue;
        }
        auto split=line.find('=');
        if (section<0 || split==line.npos) return {};
        auto key=trim(line.substr(0,split)), val=trim(line.substr(split+1));
        unsigned bit=0;
        if (section==0) {
            if (key=="Name" && val=="Fufu Lite") bit=1;
            else if (key=="File" && val=="FufuLite.dll") bit=2;
            else if (key=="GameVersion" && val==version) bit=4;
            else if (key=="Description" || key=="Version") continue;
            else return {};
        } else {
            if (key=="Name" || key=="Type") continue;
            if (key!="Value") return {};
            bit=4u<<section;
            if (section==2) {
                auto n=fps(val);
                if (!n) return {};
                out.selected_fps=*n;
            } else {
                if (val!="0" && val!="1") return {};
                (section==1 ? out.enable_fps_override : out.disable_fog) = val=="1";
            }
        }
        if (keys & bit) return {};
        keys |= bit;
    }
    if (keys!=63 || sections!=15) return {};
    return out;
}

inline std::string serialize(const Settings& cfg) {
    return std::string("[General]\nName = Fufu Lite\nDescription = 解锁帧率与禁用雾气效果\n"
        "File = FufuLite.dll\nVersion = 1.0.0\nGameVersion = ") + std::string(version) +
        "\n\n[FpsUnlock]\nName = 解锁帧率限制\nType = bool\nValue = " +
        (cfg.enable_fps_override ? "1" : "0") +
        "\n\n[TargetFps]\nName = 目标帧率\nType = int\nValue = " + std::to_string(cfg.selected_fps) +
        "\n\n[DisableFog]\nName = 禁用雾气效果\nType = bool\nValue = " +
        (cfg.disable_fog ? "1\n" : "0\n");
}
} // namespace lite
