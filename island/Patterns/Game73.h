/*
Copyright (c) FufuLauncher Dev Team. All rights reserved.
Licensed under the AGPL-3.0 License.
*/
#pragma once
#include "../Core/Compatibility.h"
#include "Patterns.h"

namespace Game73
{
    struct Image
    {
        uint32_t size;
        uint32_t timestamp;

        bool Matches() const
        {
            if (Compatibility::GetImageSize() != size) return false;
            const auto base = reinterpret_cast<const uint8_t*>(GetModuleHandleW(nullptr));
            const auto dos = reinterpret_cast<const IMAGE_DOS_HEADER*>(base);
            const auto nt = reinterpret_cast<const IMAGE_NT_HEADERS64*>(base + dos->e_lfanew);
            return nt->FileHeader.TimeDateStamp == timestamp;
        }
    };

    // YuanShen.exe SHA-256 b77b586ddc5d69ec7f1f70db3c44dcf18fe2a59842f7277427215a4c99f7645e
    inline constexpr Image CN{0x164BE000, 0x6B0FE040};
    // GenshinImpact.exe SHA-256 c4710d789c15879e99c9239d96ed2b8f78fe4d500bfac5e626e50dc63de8b7dc
    inline constexpr Image OS{0x164CB000, 0x6B0FEFC5};

    inline const Image& SelectedImage()
    {
        return Offsets::IsOS ? OS : CN;
    }

    struct Location
    {
        uint32_t rva;
        uint32_t length;
        const char* bytes;

        template<size_t N>
        constexpr Location(uint32_t address, const char (&pattern)[N]) :
            rva(address), length(N / 3), bytes(pattern)
        {
            static_assert(N % 3 == 0, "Use space-separated two-digit bytes");
        }
    };

    // Each pair is ordered CN, OS. Never scan for a substitute on mismatch.
    struct Site
    {
        Location cn;
        Location os;

        constexpr Site(Location cn, Location os) : cn(cn), os(os) {}

        const Location& Selected() const { return Offsets::IsOS ? os : cn; }

        uint8_t* Resolve() const
        {
            const auto& image = SelectedImage();
            const auto& loc = Selected();
            if (!image.Matches() || loc.rva >= image.size || loc.length > image.size - loc.rva) return nullptr;
            auto address = reinterpret_cast<uint8_t*>(GetModuleHandleW(nullptr)) + loc.rva;
            return Scanner::ScanUniqueMainMod(loc.bytes, address, loc.length) == address ? address : nullptr;
        }
    };

    // Non-leaf entries must also start at an x64 unwind boundary.
    // Leaf thunks and instruction sites inside a function use Site.
    struct Entry : Site
    {
        using Site::Site;

        uint8_t* Resolve() const
        {
            if (!SelectedImage().Matches()) return nullptr;
            const auto& loc = Selected();
            return static_cast<uint8_t*>(Compatibility::ResolveFunctionEntry(loc.rva, loc.bytes, loc.length));
        }
    };
    inline constexpr Site GetFrameCount{
        {0x004D24D0, "E9 6B 8F D4 00 CC CC CC"},
        {0x004CEF30, "E9 4B 43 D4 00 CC CC CC"}};
    inline constexpr Site SetFrameCount{
        {0x004EBD70, "E9 DB F6 D2 00 CC CC CC"},
        {0x004E6E20, "E9 6B C4 D2 00 CC CC CC"}};
    inline constexpr Entry ChangeFOV{
        {0x01514310, "40 53 48 83 EC 60 0F 29 74 24 50 48 8B D9 0F 28 F1 E8 2A C9 D4 FF 48 85"},
        {0x0150C150, "40 53 48 83 EC 60 0F 29 74 24 50 48 8B D9 0F 28 F1 E8 2A C9 D4 FF 48 85"}};
    inline constexpr Site DisplayFog{
        {0x0152A070, "0F B6 02 88 01 8B 42 04 89 41 04 F3 0F 10 52 14 F3 0F 10 4A 10 F3 0F 10"},
        {0x01521EB0, "0F B6 02 88 01 8B 42 04 89 41 04 F3 0F 10 52 14 F3 0F 10 4A 10 F3 0F 10"}};
}
