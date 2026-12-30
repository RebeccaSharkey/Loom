// © 2025 Ctrl Alt Delete Games. All rights reserved.

#define LOOM_SSE41
#include "SSE.inl"

namespace Loom::Math::Detail
{
    constinit const Backend SSE41{"SSE41", Simd<float32>(), Simd<float64>()};
}
