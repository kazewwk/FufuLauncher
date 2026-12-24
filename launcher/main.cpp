// SPDX-License-Identifier: MIT
#include "game.hpp"
#include "events.hpp"
#include "registry.hpp"
#include "resource.h"
#include <commdlg.h>
#include <commctrl.h>
#include <memory>
#pragma comment(linker,"/manifestdependency:\"type='win32' name='Microsoft.Windows.Common-Controls' version='6.0.0.0' processorArchitecture='*' publicKeyToken='6595b64144ccf1df' language='*'\"")

namespace {
using namespace app;
constexpr UINT_PTR timer=45;
struct Launcher {
    HWND win{};
    HFONT font=nullptr;
    fs::path logs;
    Log log;
    Game game;
    bool busy=false, collecting=false, prefsSkipped=false;
    unsigned polls=0;
    DWORD exitCode=0;
    bool haveCode=false;
    std::wstring detail;
    explicit Launcher(const fs::path& data):logs(data.empty()?data:data/L"logs"),log(logs){}
    ~Launcher(){ if(font) DeleteObject(font); }
    void note(const std::string& line) {
        if(!log.write(line)) SetDlgItemTextW(win,LOG_HINT,L"无法写入日志，请检查本地目录权限与磁盘空间。");
    }
    void status(const std::wstring& s){SetDlgItemTextW(win,STATUS,s.c_str());}
    fs::path path() const {
        std::wstring p(32768,L'\0');
        int n=GetDlgItemTextW(win,GAME_PATH,p.data(),static_cast<int>(p.size()));
        p.resize(n);
        return tidy(std::move(p));
    }
    void setBusy(bool b) {
        busy=b;
        for(int id : {PLAY,BROWSE,GAME_PATH,FRAME,FOG}) EnableWindow(GetDlgItem(win,id),!b);
        SetDlgItemTextW(win,PLAY,b?L"启动中…":L"启动游戏(&S)");
    }
    void idle() {
        KillTimer(win,timer);
        game.close();
        collecting=false;
        setBusy(false);
    }
    void refresh() {
        const auto p=path();
        auto n=p.filename().wstring();
        SetDlgItemTextW(win,BADGE,gameName(n)?(cn(n)?L"国服":L"国际服"):L"请选择游戏程序");
    }
    void init() {
        LOGFONTW lf{};
        if(GetObjectW(reinterpret_cast<HFONT>(SendMessageW(win,WM_GETFONT,0,0)),sizeof(lf),&lf)) {
            lf.lfHeight=lf.lfHeight*3/2;
            lf.lfWeight=FW_BOLD;
            font=CreateFontIndirectW(&lf);
            if(font) SendDlgItemMessageW(win,HEADLINE,WM_SETFONT,reinterpret_cast<WPARAM>(font),TRUE);
        }
        SendDlgItemMessageW(win,GAME_PATH,EM_SETLIMITTEXT,32767,0);
        DWORD flags=0; auto p=readSelection(flags);
        SetDlgItemTextW(win,GAME_PATH,p.c_str());
        CheckDlgButton(win,FRAME,flags&1?BST_CHECKED:BST_UNCHECKED);
        CheckDlgButton(win,FOG,flags&2?BST_CHECKED:BST_UNCHECKED);
        refresh();
        if(!p.empty()) status(valid(path())?L"已记住上次的游戏路径，可直接启动。":L"上次的游戏路径已失效，请重新选择。");
        note("launcher_open version=1.1.0");
    }
    void browse() {
        wchar_t picked[32768]{};
        OPENFILENAMEW of{}; of.lStructSize=sizeof of; of.hwndOwner=win;
        of.lpstrFile=picked; of.nMaxFile=32768;
        of.lpstrTitle=L"选择原神游戏程序";
        of.lpstrFilter=L"原神游戏程序\0YuanShen.exe;GenshinImpact.exe\0\0";
        of.Flags=OFN_EXPLORER|OFN_FILEMUSTEXIST|OFN_NOCHANGEDIR|OFN_PATHMUSTEXIST;
        if(GetOpenFileNameW(&of)) {
            SetDlgItemTextW(win,GAME_PATH,picked);
            status(valid(path())?L"点击「启动游戏」后记住路径。":L"所选文件无效，请选择 64 位原神游戏程序。");
        } else if (auto e=CommDlgExtendedError()) {
            note("file_dialog_failed code="+hex(e)); status(L"无法打开文件选择器，可直接粘贴游戏路径。");
        }
    }
    void play() {
        if(busy) return;
        auto p=path();
        if(p.empty()) {browse();p=path();if(p.empty()) return;}
        if(!valid(p)) {
            note("start_rejected reason=invalid_game_path");
            status(L"请选择本地的 YuanShen.exe 或 GenshinImpact.exe。请勿选择官方启动器或快捷方式。");
            SendMessageW(win,WM_NEXTDLGCTL,reinterpret_cast<WPARAM>(GetDlgItem(win,GAME_PATH)),TRUE);
            SendDlgItemMessageW(win,GAME_PATH,EM_SETSEL,0,-1);
            return;
        }
        if(alreadyRunning()) {
            note("start_rejected reason=already_running");
            status(L"检测到原神已在运行，本次未修改设置或重复启动。"); return;
        }
        setBusy(true);
        Choices opt{IsDlgButtonChecked(win,FRAME)==BST_CHECKED,IsDlgButtonChecked(win,FOG)==BST_CHECKED};
        bool china=cn(p.filename().wstring());
        auto version=gameVersion(p);
        note("launch_requested region="+std::string(china?"CN":"Global")+" version="+
             (version.empty()?"unknown":utf8(version))+" raise60="+std::to_string(opt.raise60)+
             " volumetric_fog_off="+std::to_string(opt.fogOff));
        DisplayPrefs prefs;
        auto pr=prefs.apply(china,opt);
        static constexpr const char* results[]={"unchanged","applied","unavailable","unsupported","conflict","failed"};
        note("graphics_preferences result="+std::string(results[pr]));
        prefsSkipped=pr!=DisplayPrefs::unchanged && pr!=DisplayPrefs::applied;
        const auto err=game.start(win,p);
        if(err) {
            auto rollback=prefs.rollback();
            note("start_failed win32="+std::to_string(err)+" code="+hex(err)+" rollback_ok="+std::to_string(rollback));
            idle();
            status((err==ERROR_CANCELLED?std::wstring(L"已取消 Windows 启动授权。"):
                    L"启动失败，Windows 错误码 "+std::to_wstring(err)+L"。请检查游戏文件和权限。")+
                    (rollback?L"":L"未能回退画质设置，请在游戏中确认。"));
            return;
        }
        auto saved=remember(p,(opt.raise60?1u:0u)|(opt.fogOff?2u:0u));
        note("game_started pid="+std::to_string(game.id.pid)+" creation="+std::to_string(game.id.born)+
             " path_saved="+std::to_string(saved));
        if(!game.handle || !SetTimer(win,timer,1000,nullptr)) {
            note("monitor_unavailable");
            idle();status(L"已发出启动请求，但无法跟踪本次退出状态。");return;
        }
        SetDlgItemTextW(win,PLAY,L"运行中");
        status(std::wstring(prefsSkipped?L"已启动。画质配置不兼容或无法写入，保留了游戏原设置。":L"已启动，正在记录退出状态。")+
               (saved?L"可最小化此窗口。":L"未能记住路径。"));
    }
    void tick() {
        if(!game.handle) return;
        if(!collecting) {
            auto wait=WaitForSingleObject(game.handle,0);
            if(wait==WAIT_TIMEOUT) return;
            if(wait!=WAIT_OBJECT_0) {
                note("monitor_failed win32="+std::to_string(GetLastError()));idle();
                status(L"无法继续跟踪游戏，退出原因未知。");return;
            }
            haveCode=GetExitCodeProcess(game.handle,&exitCode)!=FALSE;
            auto elapsed=GetTickCount64()-game.started;
            auto code=haveCode?hex(exitCode):std::string("unknown");
            note("game_exit pid="+std::to_string(game.id.pid)+" duration_ms="+std::to_string(elapsed)+" code="+code);
            detail=L"运行 "+std::to_wstring(elapsed/1000)+L" 秒，退出码 "+std::wstring(code.begin(),code.end())+L"。";
            collecting=true; polls=0;
            SetDlgItemTextW(win,PLAY,L"检查退出记录…");
            status(L"游戏已退出，正在检查 Windows 应用程序错误记录。");
        }
        ++polls;
        if(polls!=1 && polls!=3 && polls!=6 && polls!=11) return;
        DWORD error=0;
        auto fault=findFault(game.id,error);
        if(fault) {
            auto code=hex(fault->code);
            note("application_error event=1000 pid="+std::to_string(game.id.pid)+" module="+utf8(fault->module)+
                " exception="+code);
            status(L"Windows 记录到游戏崩溃。故障模块 "+fault->module+L"，异常代码 "+std::wstring(code.begin(),code.end())+L"。");
            idle();return;
        }
        if(!error && polls<(haveCode && exitCode==0 ? 3u:11u)) return;
        bool cleanExit=haveCode && exitCode==0;
        note("diagnosis pid="+std::to_string(game.id.pid)+" result="+(cleanExit?"exit_zero":"unknown")+
              " event_query="+(error?std::to_string(error):std::string("no_match")));
        status(detail+(cleanExit?L"未确认崩溃。":L"退出原因未知。")+(error?L"未能读取对应的系统事件。":L""));
        idle();
    }
    void openLogs() {
        std::error_code ec;
        if(logs.empty() || !fs::is_directory(logs,ec) ||
            reinterpret_cast<INT_PTR>(ShellExecuteW(win,L"open",logs.c_str(),nullptr,nullptr,SW_SHOWNORMAL))<=32)
            status(L"无法打开日志文件夹，请检查本地应用数据目录。");
    }
};
INT_PTR CALLBACK dialog(HWND win,UINT msg,WPARAM w,LPARAM l) {
    auto* ui=reinterpret_cast<Launcher*>(GetWindowLongPtrW(win,DWLP_USER));
    try {
        if(msg==WM_INITDIALOG) {
            ui=reinterpret_cast<Launcher*>(l);ui->win=win;
            SetWindowLongPtrW(win,DWLP_USER,l);
            ui->init();return TRUE;
        }
        if(!ui) return FALSE;
        if(msg==WM_CLOSE || (msg==WM_COMMAND && LOWORD(w)==IDCANCEL)) {
            if(ui->busy && MessageBoxW(win,L"关闭启动器将停止本次日志跟踪，不会关闭游戏。确定退出吗？",
                          L"Fufu Lite",MB_YESNO|MB_ICONQUESTION|MB_DEFBUTTON2)!=IDYES) return TRUE;
            if(ui->busy) ui->note("tracking_stopped_by_user");
            ui->idle();EndDialog(win,0);return TRUE;
        }
        if(msg==WM_TIMER && w==timer){ui->tick();return TRUE;}
        if(msg==WM_COMMAND) {
            switch(LOWORD(w)) {
                case GAME_PATH:
                    if(HIWORD(w)==EN_CHANGE && !ui->busy) {
                        ui->refresh();
                        ui->status(gameName(ui->path().filename().wstring()) ?
                                   L"点击「启动游戏」后记住路径。" : L"选择 YuanShen.exe 或 GenshinImpact.exe。");
                    }
                    break;
                case BROWSE:ui->browse();return TRUE;
                case PLAY: case IDOK:ui->play();return TRUE;
                case OPEN_LOG:ui->openLogs();return TRUE;
            }
        }
    } catch (...) {
        if(ui){ui->note("launcher_operation_failed");ui->idle();ui->status(L"操作失败，请检查路径与文件访问权限。");}
        return TRUE;
    }
    return FALSE;
}
}
int WINAPI wWinMain(HINSTANCE instance,HINSTANCE,PWSTR args,int) {
    if(std::wstring_view(args)==L"--check")
        return FindResourceW(instance,MAKEINTRESOURCEW(IDD_MAIN),RT_DIALOG)?0:1;
    SetProcessDpiAwarenessContext(DPI_AWARENESS_CONTEXT_PER_MONITOR_AWARE_V2);
    auto mutex=CreateMutexW(nullptr,FALSE,L"Local\\FufuLite.GameLauncher.1");
    if(!mutex) return 1;
    if(GetLastError()==ERROR_ALREADY_EXISTS) {
        MessageBoxW(nullptr,L"启动器已经打开，请返回已有窗口。",L"Fufu Lite",MB_ICONINFORMATION);
        CloseHandle(mutex);return 0;
    }
    const auto com=CoInitializeEx(nullptr,COINIT_APARTMENTTHREADED|COINIT_DISABLE_OLE1DDE);
    Launcher ui(app::dataDir());
    auto ret=DialogBoxParamW(instance,MAKEINTRESOURCEW(IDD_MAIN),nullptr,dialog,reinterpret_cast<LPARAM>(&ui));
    if(SUCCEEDED(com)) CoUninitialize();
    CloseHandle(mutex);
    return ret<0?1:0;
}
