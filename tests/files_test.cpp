// SPDX-License-Identifier: MIT
#include "../common/files.hpp"
#include <iostream>
#define REQUIRE(x) do { if(!(x)) {std::cerr<<"Failed: " #x " at "<<__LINE__<<'\n'; return 1;} } while(false)
int main() {
    using namespace lite;
    auto dir=fs::temp_directory_path()/(L"芙芙 设置测试 "+std::to_wstring(GetCurrentProcessId()));
    REQUIRE(fs::create_directory(dir));
    auto file=dir/L"config.ini";
    auto first=serialize({false,120,true}), second=serialize({true,144,false});
    REQUIRE(!read(file));
    REQUIRE(!save(file,first,""));
    std::ofstream(file,std::ios::binary)<<first;
    REQUIRE(read(file)==first);
    REQUIRE(save(file,second,first));
    REQUIRE(read(file)==second);
    REQUIRE(!save(file,first,first));
    REQUIRE(!save(file,"[General]\n",second));
    REQUIRE(read(file)==second);
    auto foreign="[General]\ngame_version=7.3.0\n";
    std::ofstream(file,std::ios::binary)<<foreign;
    REQUIRE(!save(file,first,foreign));
    REQUIRE(read(file)==foreign);
    REQUIRE(fs::remove(file));
    REQUIRE(fs::remove(dir));
}
