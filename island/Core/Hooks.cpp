/*
Copyright (c) FufuLauncher Dev Team. All rights reserved.
Licensed under the AGPL-3.0 License.
*/
#include "Hooks.h"
#include "Utils.h"
#include "SharedState.h"
#include "../Config/Config.h"
#include "../MinHook/MinHook.h"
#include "../Visual/Visual.h"
#include "../Patterns/Game73.h"

static void StoreGameAddress(const char* name, void* address, std::atomic<void*>& target)
{
    if (!address)
    {
        std::cout << "[WARN] " << name << " failed 7.3 entry validation.\n";
        return;
    }
    target.store(address);
}

template<typename Callback>
static void InstallGameHook(const char* name, void* address, Callback callback, std::atomic<void*>& original)
{
    if (!address)
    {
        std::cout << "[WARN] " << name << " failed 7.3 entry validation.\n";
        return;
    }
    void* trampoline = nullptr;
    if (MH_CreateHook(address, reinterpret_cast<void*>(callback), &trampoline) != MH_OK)
    {
        std::cout << "[ERR] " << name << " hook creation failed.\n";
        return;
    }
    original.store(trampoline);
    std::cout << "[SCAN] " << name << " hook ready.\n";
}


void WINAPI hk_ChangeFov(void* __this, float value)
{

    auto& cfg = Config::Get();
    if (cfg.enable_fps_override)
    {
        auto setFps = (tSetFrameCount)o_SetFrameCount.load();
        if (IsValid(setFps)) SafeInvoke([&]() { setFps(cfg.selected_fps); });
    }
    auto orig = (tChangeFov)o_ChangeFov.load();
    if (orig) orig(__this, value);
}

bool Hooks::Init()
{

    if (MH_Initialize() != MH_OK) return false;
    const auto& cfg = Config::Get();
    if (cfg.enable_fps_override)
    {
        StoreGameAddress("SetFrameCount", Game73::SetFrameCount.Resolve(), o_SetFrameCount);
        InstallGameHook("ChangeFOV", Game73::ChangeFOV.Resolve(), hk_ChangeFov, o_ChangeFov);
        if (!o_SetFrameCount.load() || !o_ChangeFov.load()) return false;
    }
    if (cfg.disable_fog)
    {
        InstallGameHook("DisplayFog", Game73::DisplayFog.Resolve(), hk_DisplayFog, o_DisplayFog);
        if (!o_DisplayFog.load()) return false;
    }
    if (MH_EnableHook(MH_ALL_HOOKS) != MH_OK)
    {
        std::cout << "[SCAN] MH_EnableHook Failed!" << '\n';
        return false;
    }

    return true;
}
