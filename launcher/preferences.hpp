// SPDX-License-Identifier: MIT
#pragma once
#include <nlohmann/json.hpp>
#include <string>
#include <optional>

namespace app {
// Edit only existing, unambiguous numeric values in the two graphics settings.
// Re-serializing the complete profile would risk losing unrelated settings.
struct Choices { bool raise60=false, fogOff=false; };
using Json=nlohmann::ordered_json;
inline bool replaceOnce(std::string& raw,const std::string& oldValue,const std::string& newValue) {
    auto pos=raw.find(oldValue);
    if (pos==std::string::npos || raw.find(oldValue,pos+1)!=std::string::npos) return false;
    raw.replace(pos,oldValue.size(),newValue);
    return true;
}
inline std::optional<std::string> graphics(const std::string& source,Choices options) {
    if (!options.raise60 && !options.fogOff) return source;
    if (source.empty() || source.size()>4*1024*1024) return {};
    try {
        auto bytes=source;
        while(!bytes.empty() && bytes.back()==0) bytes.pop_back();
        if (bytes.find('\0')!=std::string::npos) return {};
        auto root=Json::parse(bytes);
        if (!root.is_object()) return {};
        std::string result=bytes;
        for (int pass=0;pass<2;pass++) {
            auto field=pass?"globalPerfData":"graphicsData";
            auto array=pass?"saveItems":"customVolatileGrades";
            auto key=pass?"entryType":"key";
            auto value=pass?"index":"value";
            const auto original=root.at(field).get<std::string>();
            auto inner=Json::parse(original);
            auto& entries=inner.at(array);
            if (!entries.is_array() || entries.size()>256) return {};
            bool fpsSeen=false, fogSeen=false;
            std::string edited=original;
            for (auto& entry:entries) {
                if(!entry.is_object() || !entry.at(key).is_number_integer()) return {};
                auto id=entry.at(key);
                bool isFps=id==1 && options.raise60;
                bool isFog=id==9 && options.fogOff;
                if (!isFps && !isFog) continue;
                bool& seen=isFps?fpsSeen:fogSeen;
                if (seen || !entry.at(value).is_number_integer()) return {};
                seen=true;
                // graphicsData is 1-based, globalPerfData is 0-based.
                int base=pass?0:1;
                auto old=entry.at(value).get<std::int64_t>();
                if (!entry.at(value).is_number_unsigned() || old<base ||
                     old>base+(isFps?2:1)) return {};
                int desired=base+(isFps?1:0);
                if (old==desired) continue;
                auto token=entry.dump();
                entry[value]=desired;
                if (!replaceOnce(edited,token,entry.dump())) return {};
            }
            if ((options.raise60 && !fpsSeen) || (options.fogOff && !fogSeen)) return {};
            if(Json::parse(edited)!=inner) return {};
            if (edited!=original && !replaceOnce(result,Json(original).dump(),Json(edited).dump())) return {};
            root[field]=edited;
        }
        if (Json::parse(result)!=root || result.size()!=bytes.size()) return {};
        result.append(source.size()-bytes.size(),'\0');
        return result;
    } catch(const std::exception&) { return {}; }
}
}
