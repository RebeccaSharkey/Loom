// © 2025 Ctrl Alt Delete Games. All rights reserved.

#define LOOM_SCALAR_REFERENCE
#include "Portable.inl"

namespace Loom::Math::Detail
{
    constinit const Backend Scalar{"Scalar", Portable<float32>(), Portable<float64>()};
}
