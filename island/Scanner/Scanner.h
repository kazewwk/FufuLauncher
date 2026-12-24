/*
Copyright (c) FufuLauncher Dev Team. All rights reserved.
Licensed under the AGPL-3.0 License.
*/
#pragma once
#include <cstddef>
#include <string>

namespace Scanner
{
    // Unique match in executable sections of the main module; optionally
    // restrict the search to a function/range. Missing or ambiguous => nullptr.
    void* ScanUniqueMainMod(const std::string& signature, void* within = nullptr, size_t size = 0);
}
