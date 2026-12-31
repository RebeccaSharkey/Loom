// © 2025 Ctrl Alt Delete Games. All rights reserved.

#include "Kernels.h"
#include "Features.h"

#if defined(LOOM_MATH_X64)
#if defined(_MSC_VER)
#include <intrin.h>
#else
#include <cpuid.h>
#endif
#endif

namespace Loom::Math::Detail
{
#if defined(LOOM_MATH_X64)
    namespace
    {
        Registers Query(uint32 leaf)
        {
#if defined(_MSC_VER)
            int r[4];
            __cpuidex(r, static_cast<int>(leaf), 0);
            return {uint32(r[0]), uint32(r[1]), uint32(r[2]), uint32(r[3])};
#else
            Registers r;
            __cpuid_count(leaf, 0, r.A, r.B, r.C, r.D);
            return r;
#endif
        }

        uint32 ReadState()
        {
#if defined(_MSC_VER)
            return uint32(_xgetbv(0));
#else
            uint32 low, high;
            __asm__ volatile("xgetbv" : "=a"(low), "=d"(high) : "c"(0));
            return low;
#endif
        }
    } // namespace
#endif

    const Backend* Available(ISA isa)
    {
#if defined(LOOM_MATH_X64)
        static const Features cpu = Detect(Query, ReadState);
#endif
        switch (isa)
        {
        case ISA::Scalar:
            return &Scalar;
        case ISA::Auto:
            return &Auto;
#if defined(LOOM_MATH_X64)
        case ISA::SSE2:
            return &SSE2;
        case ISA::SSE41:
            return cpu.bSSE41 ? &SSE41 : nullptr;
        case ISA::AVX:
            return cpu.bAVX ? &AVX : nullptr;
        case ISA::AVX2:
            return cpu.bAVX2 ? &AVX2 : nullptr;
        case ISA::AVX2FMA:
            return cpu.bAVX2 && cpu.bFMA ? &AVX2FMA : nullptr;
#endif
        default:
            return nullptr;
        }
    }

    const Backend& Selected(size_t count)
    {
#if defined(LOOM_MATH_X64)
        if (count < 8)
        {
            return Auto;
        }
        static const Backend selection = []
        {
            if (const auto* avx = Available(ISA::AVX))
            {
                return *avx;
            }
            Backend baseline = Auto;
            baseline.Name = "Auto + SSE2";
            baseline.Single.Normalize = SSE2.Single.Normalize;
            baseline.Double.Normalize = SSE2.Double.Normalize;
#if defined(_MSC_VER)
            baseline.Single.Points = SSE2.Single.Points;
            baseline.Single.Directions = SSE2.Single.Directions;
            baseline.Double.Points = SSE2.Double.Points;
            baseline.Double.Directions = SSE2.Double.Directions;
#elif defined(__GNUC__) && !defined(__clang__)
            baseline.Single.Add = SSE2.Single.Add;
            baseline.Double.Add = SSE2.Double.Add;
#endif
            return baseline;
        }();
        return selection;
#else
        (void)count;
        return Auto;
#endif
    }
} // namespace Loom::Math::Detail
