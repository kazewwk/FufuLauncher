// SPDX-License-Identifier: MIT
#include "../launcher/log.hpp"
#include "../launcher/preferences.hpp"
#include <iostream>
#include <iterator>
#define CHECK(cond) do { if(!(cond)){ std::cerr<<"Failure on line "<<__LINE__<<" "<<#cond<<'\n'; return 1; } } while(false)
using namespace app;
static std::string content(const fs::path& file) {
    std::ifstream in(file,std::ios::binary);
    return {std::istreambuf_iterator<char>(in),{}};
}
int main() {
    const auto dir=fs::temp_directory_path()/("fufu-log-"+std::to_string(std::chrono::steady_clock::now().time_since_epoch().count()));
    CHECK(fs::create_directory(dir));
    std::ofstream(dir/"do-not-touch.log")<<"unrelated";
    static_assert(Log::limit==209715200);
    Log log(dir,20*100);
    for (int i=0;i<75;++i) CHECK(log.write(std::string(40,'a')+" seq="+std::to_string(i)));
    std::uintmax_t size=0;
    for(unsigned i=0;i<Log::count;i++) {
        CHECK(fs::is_regular_file(log.slot(i)));
        size+=fs::file_size(log.slot(i));
        CHECK(content(log.slot(i)).find("seq="+std::to_string(74-i))!=std::string::npos);
    }
    CHECK(size<=2000);
    CHECK(content(dir/"do-not-touch.log")=="unrelated");
    CHECK(!log.write(std::string(400,'x')));
    CHECK(clean("one\ninjected\rrecord")=="one injected record");
    CHECK(log.write("ok"));
    CHECK(content(log.slot(0)).find("ok")!=std::string::npos);
    fs::remove_all(dir);
    Session game{456,999999,L"YuanShen.exe"};
    CHECK(matches(game,456,999999,L"YUANSHEN.EXE"));
    CHECK(!matches(game,456,999998,L"YuanShen.exe"));
    CHECK(!matches(game,457,999999,L"YuanShen.exe"));
    CHECK(!matches(game,456,999999,L"Other.exe"));
    CHECK(!matches(Session{},0,0,L""));
    CHECK(from_hex("0x1c8")==456);
    CHECK(from_hex("c0000005")==0xc0000005u);
    CHECK(from_hex("1000")==4096);
    CHECK(!from_hex("12x") && !from_hex("0x") && !from_hex("10000000000000000"));
    std::string g=R"({"currentVolatielGrade":-1,"customVolatileGrades":[{"key":1,"value":1},{"key":9,"value":2},{"key":12,"value":1}]})";
    std::string p=R"({"saveItems":[{"entryType":1,"index":0,"itemVersion":"7.3"},{"entryType":9,"index":1,"itemVersion":"7.3"}]})";
    Json profile={{"graphicsData",g},{"globalPerfData",p},{"opaqueData","unchanged"}};
    auto input=profile.dump()+std::string(1,'\0');
    for(bool raise : {false,true}) for(bool fog: {false,true}) {
        auto out=graphics(input,{raise,fog});
        CHECK(out && out->size()==input.size() && out->back()==0);
        auto result=Json::parse(out->c_str());
        CHECK(result.at("opaqueData")=="unchanged");
        auto first=Json::parse(result.at("graphicsData").get<std::string>()).at("customVolatileGrades");
        auto second=Json::parse(result.at("globalPerfData").get<std::string>()).at("saveItems");
        CHECK(first.at(0).at("value")==1+raise && second.at(0).at("index")==int(raise));
        CHECK(first.at(1).at("value")==2-fog && second.at(1).at("index")==1-fog);
        CHECK(first.at(2).at("value")==1);
        CHECK(graphics(*out,{raise,fog})==out);
    }
    CHECK(!graphics("{}", {true,false}));
    CHECK(!graphics("bad data", {false,true}));
    profile["graphicsData"]=R"({"customVolatileGrades":[{"key":1,"value":4}]})";
    CHECK(!graphics(profile.dump(),{true,false}));
    profile["graphicsData"]=R"({"customVolatileGrades":[{"key":9,"value":1},{"key":9,"value":2}]})";
    CHECK(!graphics(profile.dump(),{false,true}));
    std::cout<<"Log rotation, correlation and graphics preference isolation passed.\n";
}
