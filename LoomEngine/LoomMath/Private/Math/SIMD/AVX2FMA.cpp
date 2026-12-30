// © 2025 Ctrl Alt Delete Games. All rights reserved.

#define LOOM_FMA
#include "AVX.inl"

namespace Loom::Math::Detail
{
    constinit const Backend AVX2FMA{"AVX2FMA", Simd<float32>(), Simd<float64>()};
}
