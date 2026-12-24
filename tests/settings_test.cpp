// SPDX-License-Identifier: MIT
#include "../common/settings.hpp"
#include <fstream>
#include <iostream>
#include <iterator>
#define REQUIRE(x) do { if(!(x)) {std::cerr<<"Failed: " #x " at "<<__LINE__<<'\n'; return 1;} } while(false)
int main(int argc,char** argv) {
    REQUIRE(argc==2);
    std::ifstream input(argv[1]);
    std::string raw((std::istreambuf_iterator<char>(input)), {});
    REQUIRE(raw==lite::serialize({}));
    auto defaults=lite::parse(raw);
    REQUIRE(defaults && !defaults->active() && defaults->selected_fps==120);
    for (bool unlock : {false,true}) for (bool fog : {false,true})
        for (int n : {1,60,90,120,144,165,240,1000}) {
            auto text=lite::serialize({unlock,n,fog});
            auto out=lite::parse(text);
            REQUIRE(out && out->enable_fps_override==unlock && out->selected_fps==n && out->disable_fog==fog);
            REQUIRE(out->active()==(unlock || fog));
            REQUIRE(lite::parse("\xEF\xBB\xBF" + text));
        }
    std::string crlf;
    for (char c:raw) { if (c=='\n') crlf+='\r'; crlf+=c; }
    REQUIRE(lite::parse(crlf));
    REQUIRE(lite::fps(" 120 ")==120);
    for (auto s: {""," ","1.5","-1","1e2","144a","0","1001","123456789123456789"}) REQUIRE(!lite::fps(s));
    auto replace=[&](std::string from,std::string to) {
        auto s=raw;
        auto at=s.find(from);
        if(at==std::string::npos) return true;
        s.replace(at,from.size(),to);
        return lite::parse(s).has_value();
    };
    REQUIRE(!replace("7.3.*","7.4.*"));
    REQUIRE(!replace("7.3.*","*"));
    REQUIRE(!replace("Name = Fufu Lite","Name = Other"));
    REQUIRE(!replace("FufuLite.dll","Other.dll"));
    REQUIRE(!replace("Value = 0","Value = 2"));
    REQUIRE(!replace("Value = 120","Value = 0"));
    REQUIRE(!replace("Value = 120","Value = 120\nValue = 144"));
    REQUIRE(!lite::parse(raw+"[Extra]\nValue = 1\n"));
    REQUIRE(!lite::parse(raw+"[DisableFog]\nValue = 0\n"));
    REQUIRE(!lite::parse(raw.substr(0,raw.find("[DisableFog]"))));
    REQUIRE(!lite::parse(raw+std::string(1,'\0')));
    REQUIRE(!lite::parse(raw+std::string(17000,' ')));
    REQUIRE(!lite::parse("[General]\ngame_version=7.3.0\n"));
    std::cout<<"Settings: 32 combinations, defaults, encoding, invalid inputs, profile isolation passed.\n";
}
