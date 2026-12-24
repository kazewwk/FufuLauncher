/*
Copyright (c) FufuLauncher Dev Team. All rights reserved.
Licensed under the AGPL-3.0 License.
*/
#include "Visual.h"
#include "../Core/SharedState.h"
#include "../Config/Config.h"
#include <cstring>

static thread_local SafeFogBuffer g_fogBuf = {0};

auto hk_DisplayFog(__int64 a1, __int64 a2) -> __int64
{
    if (Config::Get().disable_fog && a2)
    {
        memcpy(g_fogBuf.data, (void*)a2, 404);
        g_fogBuf.data[0] = 0;
        auto orig = (tDisplayFog)o_DisplayFog.load();
        if (orig) return orig(a1, reinterpret_cast<__int64>(g_fogBuf.data));
    }
    auto orig = (tDisplayFog)o_DisplayFog.load();
    return orig ? orig(a1, a2) : 0;
}
