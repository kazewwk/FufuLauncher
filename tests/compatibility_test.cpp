// SPDX-License-Identifier: AGPL-3.0-only
// Exercise the same client identity check from a normal, unrelated Windows test program.
#include "../island/Patterns/Patterns.h"
#include "../island/Patterns/Game73.h"
int main() {
    if (Offsets::InitOffsets()) return 1;
    if (Game73::CN.Matches() || Game73::OS.Matches()) return 2;
    return 0;
}
