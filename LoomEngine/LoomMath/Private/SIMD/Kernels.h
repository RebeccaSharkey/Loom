// © 2025 Ctrl Alt Delete Games. All rights reserved.

#pragma once

#include "ScalarTypes.h"
#include <cstddef>

namespace Loom::Math::Detail
{
    // Only plain pointers and scalars cross an ISA boundary.
    template <typename T>
    struct Streams
    {
        T* X;
        T* Y;
        T* Z;
    };
    template <typename T>
    struct Coefficients
    {
        T Rows[3][4];
    };

    template <typename T>
    struct Kernels
    {
        using Input = Streams<const T>;
        using Output = Streams<T>;
        void (*Add)(Input, Input, Output, size_t);
        void (*Dot)(Input, Input, T*, size_t);
        void (*Normalize)(Input, Output, size_t);
        void (*Directions)(const Coefficients<T>&, Input, Output, size_t);
        void (*Points)(const Coefficients<T>&, Input, Output, size_t);
    };

    struct Backend
    {
        const char* Name;
        Kernels<float32> Single;
        Kernels<float64> Double;

        template <typename T>
        const Kernels<T>& Get() const
        {
            if constexpr (sizeof(T) == sizeof(float32))
            {
                return Single;
            }
            else
            {
                return Double;
            }
        }
    };

    enum class ISA
    {
        Scalar,
        Auto,
        SSE2,
        SSE41,
        AVX,
        AVX2,
        AVX2FMA,
        Count
    };
    const Backend* Available(ISA isa);
    const Backend& Selected(size_t count);
    extern const Backend Scalar, Auto, SSE2, SSE41, AVX, AVX2, AVX2FMA;
} // namespace Loom::Math::Detail
