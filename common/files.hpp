// SPDX-License-Identifier: MIT
#pragma once
#include "settings.hpp"
#include <windows.h>
#include <filesystem>
#include <fstream>

namespace lite {
namespace fs = std::filesystem;
inline fs::path home(HMODULE module) {
    std::wstring path(32768, L'\0');
    auto n=GetModuleFileNameW(module,path.data(),static_cast<DWORD>(path.size()));
    if (!n || n>=path.size()) return {};
    path.resize(n);
    return fs::path(path).parent_path();
}
inline std::optional<std::string> read(const fs::path& path) {
    std::ifstream in(path,std::ios::binary);
    if (!in) return {};
    std::string data(16385,'\0');
    in.read(data.data(),static_cast<std::streamsize>(data.size()));
    if (in.bad() || !in.eof() || in.gcount()>16384) return {};
    data.resize(static_cast<size_t>(in.gcount()));
    return data;
}
// Use a private temporary file in the same directory, then replace in one step.
inline bool save(const fs::path& path,const std::string& bytes,const std::string& previous) {
    if (!parse(bytes) || !parse(previous) || !path.is_absolute()) return false;
    wchar_t tmp[MAX_PATH+1]{};
    if (!GetTempFileNameW(path.parent_path().c_str(),L"ffl",0,tmp)) return false;
    std::ofstream out(fs::path(tmp),std::ios::binary|std::ios::trunc);
    out.write(bytes.data(),static_cast<std::streamsize>(bytes.size()));
    out.close();
    auto original=read(path);
    if (out && original && *original==previous &&
        MoveFileExW(tmp,path.c_str(),MOVEFILE_REPLACE_EXISTING|MOVEFILE_WRITE_THROUGH)) return true;
    DeleteFileW(tmp);
    return false;
}
}
