// SPDX-License-Identifier: MIT
#include "../launcher/game.hpp"
#include "../launcher/events.hpp"
#include <iostream>
#define CHECK(c) do {if(!(c)) {std::cerr<<"Failed "<<__LINE__<<" "<<#c<<" win32="<<GetLastError()<<"\n";return 1;}}while(false)
int wmain(int argc,wchar_t** argv) {
    using namespace app;
    CHECK(argc==2);
    CHECK(!valid(L"C:\\missing\\launcher.exe"));
    CHECK(!valid(L"YuanShen.exe"));
    CHECK(!gameName(L"YuanShen.exe.lnk"));
    CHECK(!gameName(L"launcher.exe"));
    CHECK(gameName(L"GenshinImpact.exe"));
    CHECK(gameName(L"YUANSHEN.exe"));
    CHECK(tidy(L" \"C:\\demo\\game.exe\" ")==fs::path(L"C:\\demo\\game.exe"));
    EVT_VARIANT fields[10]{};
    fields[0].Type=fields[3].Type=fields[6].Type=fields[8].Type=fields[9].Type=EvtVarTypeString;
    fields[0].StringVal=L"YuanShen.exe";
    fields[3].StringVal=L"C:\\Test\\render.dll";
    fields[6].StringVal=L"c0000005";
    fields[8].StringVal=L"0x10";
    fields[9].StringVal=L"0x1ff";
    Session session{16,511,L"YuanShen.exe"};
    auto match=parseFault(session,fields,10);
    CHECK(match && match->module==L"render.dll" && match->code==0xc0000005u);
    CHECK(!parseFault(session,fields,9));
    fields[9].StringVal=L"0x200";
    CHECK(!parseFault(session,fields,10));
    fields[9].StringVal=L"0x1ff\uFF10"; // Reject non-ASCII lookalikes.
    CHECK(!parseFault(session,fields,10));
    fields[9].Type=EvtVarTypeFileTime;
    fields[9].FileTimeVal=511;
    CHECK(parseFault(session,fields,10));
    fields[8].StringVal=L"0x11";
    CHECK(!parseFault(session,fields,10));

    auto tmp=fs::temp_directory_path()/(L"Fufu 启动测试 "+std::to_wstring(GetCurrentProcessId()));
    CHECK(fs::create_directory(tmp));
    const auto exe=tmp/L"YuanShen.exe";
    fs::copy_file(argv[1],exe);
    CHECK(valid(exe));
    CHECK(SUCCEEDED(CoInitializeEx(nullptr,COINIT_APARTMENTTHREADED)));
    Game game;
    CHECK(game.start(nullptr,exe)==ERROR_SUCCESS);
    CHECK(game.handle && game.id.pid && game.id.born);
    CHECK(WaitForSingleObject(game.handle,10000)==WAIT_OBJECT_0);
    DWORD exitCode=0;
    CHECK(GetExitCodeProcess(game.handle,&exitCode) && exitCode==23);
    DWORD queryError=0;
    CHECK(!findFault(game.id,queryError));
    CHECK(queryError==ERROR_SUCCESS);
    std::cout<<"Process test exit code "<<exitCode<<"; event query status "<<queryError<<"\n";
    game.close();
    CoUninitialize();
    CHECK(fs::remove(exe));
    CHECK(fs::remove(tmp));
}
