/*
Copyright (c) FufuLauncher Dev Team. All rights reserved.
SPDX-License-Identifier: AGPL-3.0-only
Lite edition: read a single local settings snapshot at startup.
*/
#include "../../common/files.hpp"
#include "../Config/Config.h"
#include "../Patterns/Patterns.h"
#include "Hooks.h"
#include <thread>

namespace {
    lite::Settings settings;
}
const lite::Settings& Config::Get() { return settings; }

void MainWorker(HMODULE module) noexcept {
    try {
        const auto dir=lite::home(module);
        if (dir.empty()) return;
        const auto raw=lite::read(dir/L"config.ini");
        if (!raw) return;
        const auto cfg=lite::parse(*raw);
        if (!cfg || !cfg->active()) return;
        settings = *cfg;
        // The original compatibility routine rejects unrelated programs and unknown builds.
        if (!Offsets::InitOffsets()) {
            OutputDebugStringW(L"Fufu Lite: unsupported build. Both features disabled.");
            return;
        }
        if (!Hooks::Init())
            OutputDebugStringW(L"Fufu Lite: graphics initialization failed.");
    } catch (...) {
        OutputDebugStringW(L"Fufu Lite: initialization stopped.");
    }
}
BOOL APIENTRY DllMain(HMODULE hModule, DWORD ul_reason_for_call)
{
    if (ul_reason_for_call == DLL_PROCESS_ATTACH)
    {
        DisableThreadLibraryCalls(hModule);
        std::thread(MainWorker, hModule).detach();
    }
    return TRUE;
}
