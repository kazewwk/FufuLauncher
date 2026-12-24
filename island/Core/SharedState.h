/*
Copyright (c) FufuLauncher Dev Team. All rights reserved.
Licensed under the AGPL-3.0 License.
*/
#pragma once
#ifndef WIN32_LEAN_AND_MEAN
#define WIN32_LEAN_AND_MEAN
#endif
#include <windows.h>
#include <atomic>
#include <cstdint>
typedef void (WINAPI *tSetFrameCount)(int32_t);
typedef void (WINAPI *tChangeFov)(void*, float);
typedef __int64 (*tDisplayFog)(__int64, __int64);
extern std::atomic<void*> o_SetFrameCount;
extern std::atomic<void*> o_ChangeFov;
extern std::atomic<void*> o_DisplayFog;
struct SafeFogBuffer
{
    __declspec(align(16)) uint8_t data[404];
    uint8_t padding[16];
};
