// SPDX-License-Identifier: MIT
#include "../common/files.hpp"
#include "resource.h"
#include <commctrl.h>
#pragma comment(linker,"/manifestdependency:\"type='win32' name='Microsoft.Windows.Common-Controls' version='6.0.0.0' processorArchitecture='*' publicKeyToken='6595b64144ccf1df' language='*'\"")

namespace {
lite::fs::path path;
std::string previous;
lite::Settings settings;
HFONT heading=nullptr;

void message(HWND win,const wchar_t* text) {
    SetDlgItemTextW(win,IDC_RESULT,text);
}
void changed(HWND win) {
    EnableWindow(GetDlgItem(win,IDC_TARGET), IsDlgButtonChecked(win,IDC_UNLOCK)==BST_CHECKED);
    message(win,L"修改后请保存。设置将在下次启动游戏时读取。");
}
INT_PTR CALLBACK panel(HWND win, UINT msg, WPARAM w, LPARAM) {
    switch (msg) {
    case WM_INITDIALOG: {
        LOGFONTW lf{};
        if (GetObjectW(reinterpret_cast<HFONT>(SendMessageW(win,WM_GETFONT,0,0)),sizeof lf,&lf)) {
            lf.lfHeight = lf.lfHeight * 3 / 2;
            lf.lfWeight = FW_BOLD;
            heading=CreateFontIndirectW(&lf);
            if (heading) SendDlgItemMessageW(win,IDC_HEADING,WM_SETFONT,reinterpret_cast<WPARAM>(heading),TRUE);
        }
        CheckDlgButton(win,IDC_UNLOCK,settings.enable_fps_override?BST_CHECKED:BST_UNCHECKED);
        CheckDlgButton(win,IDC_FOG,settings.disable_fog?BST_CHECKED:BST_UNCHECKED);
        SendDlgItemMessageW(win,IDC_TARGET,EM_SETLIMITTEXT,8,0);
        SetDlgItemInt(win,IDC_TARGET,settings.selected_fps,FALSE);
        changed(win);
        message(win,L"仅适用于已匹配的 7.3 客户端。保存后重启游戏生效。");
        return TRUE;
    }
    case WM_CLOSE: EndDialog(win,0); return TRUE;
    case WM_COMMAND:
        switch (LOWORD(w)) {
        case IDCANCEL: EndDialog(win,0); return TRUE;
        case IDC_UNLOCK: case IDC_FOG: changed(win); return TRUE;
        case IDC_TARGET:
            if (HIWORD(w)==EN_CHANGE) changed(win);
            return FALSE;
        case IDOK: {
            auto candidate=settings;
            candidate.enable_fps_override=IsDlgButtonChecked(win,IDC_UNLOCK)==BST_CHECKED;
            candidate.disable_fog=IsDlgButtonChecked(win,IDC_FOG)==BST_CHECKED;
            char field[16]{};
            GetDlgItemTextA(win,IDC_TARGET,field,sizeof field);
            auto value=lite::fps(field);
            if (!value && candidate.enable_fps_override) {
                message(win,L"目标帧率须为 1 到 1000 之间的整数。");
                SetFocus(GetDlgItem(win,IDC_TARGET));
                return TRUE;
            }
            if (value) candidate.selected_fps=*value;
            auto next=lite::serialize(candidate);
            if (!lite::save(path,next,previous)) {
                message(win,L"保存失败。请检查目录写入权限，或重新打开面板以载入最新配置。");
                return TRUE;
            }
            previous=next;
            settings=candidate;
            SetDlgItemInt(win,IDC_TARGET,settings.selected_fps,FALSE);
            message(win,L"设置已保存。下次启动游戏时由兼容宿主加载插件。");
            return TRUE;
        }
        }
    }
    return FALSE;
}
}
int WINAPI wWinMain(HINSTANCE instance,HINSTANCE,PWSTR args,int) {
    SetProcessDpiAwarenessContext(DPI_AWARENESS_CONTEXT_PER_MONITOR_AWARE_V2);
    const auto dir=lite::home(nullptr);
    if (dir.empty()) return 1;
    path=dir/L"config.ini";
    auto data=lite::read(path);
    auto parsed=data?lite::parse(*data):std::nullopt;
    const bool check=std::wstring_view(args)==L"--check";
    const bool plugin=GetFileAttributesW((dir/L"FufuLite.dll").c_str())!=INVALID_FILE_ATTRIBUTES;
    if (check) return (parsed && plugin && FindResourceW(instance,MAKEINTRESOURCEW(IDD_LITE),RT_DIALOG))?0:2;
    if (!parsed || !plugin) {
        MessageBoxW(nullptr,L"请将面板、FufuLite.dll 和原配 config.ini 放在同一个目录。文件可能缺失或配置不匹配，未写入任何设置。",L"Fufu Lite",MB_ICONWARNING);
        return 2;
    }
    previous=*data;
    settings=*parsed;
    auto rc=DialogBoxW(instance,MAKEINTRESOURCEW(IDD_LITE),nullptr,panel);
    if (heading) DeleteObject(heading);
    return rc<0?3:0;
}
