// © 2025 Ctrl Alt Delete Games. All rights reserved.

#pragma once

#include "ScalarTypes.h"

namespace Loom::Math::Detail
{
    struct Registers
    {
        uint32 A, B, C, D;
    };

    struct Features
    {
        bool bSSE41{}, bAVX{}, bAVX2{}, bFMA{};
    };

    // Check CPU and OS support before using optional instructions.
    template <typename Query, typename ReadState>
    constexpr Features Detect(Query query, ReadState readState)
    {
        Features cpu;
        const uint32 last = query(0).A;
        if (last < 1)
        {
            return cpu;
        }
        const uint32 flags = query(1).C;
        cpu.bSSE41 = (flags & (1u << 19)) != 0;

        // Check XSAVE, OSXSAVE and AVX before XGETBV. XCR0 must enable XMM and YMM.
        constexpr uint32 mask = (1u << 26) | (1u << 27) | (1u << 28);
        if ((flags & mask) != mask || (readState() & 6) != 6)
        {
            return cpu;
        }
        cpu.bAVX = true;
        cpu.bFMA = (flags & (1u << 12)) != 0;
        if (last < 7)
        {
            return cpu;
        }

        const uint32 extended = query(7).B;
        cpu.bAVX2 = (extended & (1u << 5)) != 0;
#if defined(_MSC_VER)
        // MSVC /arch:AVX2 can also emit FMA and BMI instructions.
        constexpr uint32 bmi = (1u << 3) | (1u << 8);
        cpu.bAVX2 = cpu.bAVX2 && cpu.bFMA && (extended & bmi) == bmi;
#endif
        return cpu;
    }
} // namespace Loom::Math::Detail
