// © 2025 Ctrl Alt Delete Games. All rights reserved.

#include "AVX.inl"

namespace Loom::Math::Detail
{
    constinit const Backend AVX{"AVX", Simd<float32>(), Simd<float64>()};
}
