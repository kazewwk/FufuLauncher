/*
Copyright (c) FufuLauncher Dev Team. All rights reserved.
Licensed under the AGPL-3.0 License.
*/
#pragma once
#include <Windows.h>
#include <functional>
#include <iostream>
namespace Detail
{
    inline void Runner(void* funcPtr)
    {
        auto* f = static_cast<std::function<void()>*>(funcPtr);
        (*f)();
    }

    inline void SecureExecutor(void* funcPtr, void (*runner)(void*))
    {
        __try
        {
            runner(funcPtr);
        }
        __except (EXCEPTION_EXECUTE_HANDLER)
        {
            OutputDebugStringA("[Utils] SafeInvoke caught a crash!\n");
        }
    }
}

inline void SafeInvoke(std::function<void()> func)
{
    Detail::SecureExecutor(&func, Detail::Runner);
}

template <typename T>
bool IsValid(T ptr)
{
    if (!ptr) return false;
    return (uintptr_t)ptr > 0x10000 && (uintptr_t)ptr < 0x7FFFFFFFFFFF;
}
