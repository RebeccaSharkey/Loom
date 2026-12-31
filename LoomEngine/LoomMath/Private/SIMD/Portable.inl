// Shared by the scalar and auto-vectorized implementations.
#include "Kernels.h"
#include <cmath>

#if defined(_MSC_VER) && !defined(__clang__)
#if defined(LOOM_SCALAR_REFERENCE)
#define LOOM_BATCH_LOOP __pragma(loop(no_vector))
#else
#define LOOM_BATCH_LOOP __pragma(loop(ivdep))
#endif
#else
#define LOOM_BATCH_LOOP
#endif

namespace Loom::Math::Detail
{
    namespace
    {
        template <typename T>
        void Add(Streams<const T> a, Streams<const T> b, Streams<T> out, size_t count)
        {
            LOOM_BATCH_LOOP
            for (size_t i = 0; i < count; ++i)
            {
                out.X[i] = a.X[i] + b.X[i];
                out.Y[i] = a.Y[i] + b.Y[i];
                out.Z[i] = a.Z[i] + b.Z[i];
            }
        }

        template <typename T>
        void Dot(Streams<const T> a, Streams<const T> b, T* out, size_t count)
        {
            LOOM_BATCH_LOOP
            for (size_t i = 0; i < count; ++i)
            {
                out[i] = a.X[i] * b.X[i] + a.Y[i] * b.Y[i] + a.Z[i] * b.Z[i];
            }
        }

        template <typename T>
        void NormalizeOne(T x, T y, T z, T& ox, T& oy, T& oz)
        {
            T scale = std::abs(x);
            if (std::abs(y) > scale)
            {
                scale = std::abs(y);
            }
            if (std::abs(z) > scale)
            {
                scale = std::abs(z);
            }
            if (scale == 0 || !std::isfinite(x) || !std::isfinite(y) || !std::isfinite(z))
            {
                ox = oy = oz = 0;
                return;
            }
            x /= scale;
            y /= scale;
            z /= scale;
            const T length = std::sqrt(x * x + y * y + z * z);
            ox = x / length;
            oy = y / length;
            oz = z / length;
        }

        template <typename T>
        void Normalize(Streams<const T> a, Streams<T> out, size_t count)
        {
            LOOM_BATCH_LOOP
            for (size_t i = 0; i < count; ++i)
            {
                NormalizeOne(a.X[i], a.Y[i], a.Z[i], out.X[i], out.Y[i], out.Z[i]);
            }
        }

        template <bool bPoint, typename T>
        void TransformBatch(const Coefficients<T>& m, Streams<const T> a, Streams<T> out, size_t count)
        {
            LOOM_BATCH_LOOP
            for (size_t i = 0; i < count; ++i)
            {
                const T x = a.X[i], y = a.Y[i], z = a.Z[i];
                const auto row = [&](const T* r)
                {
                    const T v = r[0] * x + r[1] * y + r[2] * z;
                    if constexpr (bPoint)
                    {
                        return v + r[3];
                    }
                    else
                    {
                        return v;
                    }
                };
                out.X[i] = row(m.Rows[0]);
                out.Y[i] = row(m.Rows[1]);
                out.Z[i] = row(m.Rows[2]);
            }
        }

        template <typename T>
        constexpr Kernels<T> Portable()
        {
            return {Add<T>, Dot<T>, Normalize<T>, TransformBatch<false, T>, TransformBatch<true, T>};
        }
    } // namespace
} // namespace Loom::Math::Detail
