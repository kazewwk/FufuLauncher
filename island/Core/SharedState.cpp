/*
Copyright (c) FufuLauncher Dev Team. All rights reserved.
Licensed under the AGPL-3.0 License.
*/
#include "SharedState.h"
std::atomic<void*> o_SetFrameCount{nullptr};
std::atomic<void*> o_ChangeFov{nullptr};
std::atomic<void*> o_DisplayFog{nullptr};
