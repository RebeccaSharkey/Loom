#include <immintrin.h>
#include <limits>
#include "Kernels.h"

namespace Loom::Math::Detail
{
    namespace
    {
        template<typename T> struct Pack;

        template<> struct Pack<float32>
        {
            using T = float32;
            using V = __m256;
            static V Load(const T* p) { return _mm256_loadu_ps(p); }
            static void Store(T* p, V v) { _mm256_storeu_ps(p, v); }
            static V Broadcast(T x) { return _mm256_set1_ps(x); }
            static V Add(V a, V b) { return _mm256_add_ps(a, b); }
            static V Mul(V a, V b) { return _mm256_mul_ps(a, b); }
            static V Div(V a, V b) { return _mm256_div_ps(a, b); }
            static V Max(V a, V b) { return _mm256_max_ps(a, b); }
            static V Sqrt(V a) { return _mm256_sqrt_ps(a); }
            static V Abs(V a) { return _mm256_andnot_ps(Broadcast(-0.0f), a); }
            static V And(V a, V b) { return _mm256_and_ps(a, b); }
            static V Greater(V a, V b) { return _mm256_cmp_ps(a, b, _CMP_GT_OQ); }
            static V Select(V mask, V yes, V no)
            {
                return _mm256_blendv_ps(no, yes, mask);
            }
            static V MultiplyAdd(V a, V b, V c)
            {
#if defined(LOOM_FMA)
                return _mm256_fmadd_ps(a, b, c);
#else
                return Add(Mul(a, b), c);
#endif
            }
        };

        template<> struct Pack<float64>
        {
            using T = float64;
            using V = __m256d;
            static V Load(const T* p) { return _mm256_loadu_pd(p); }
            static void Store(T* p, V v) { _mm256_storeu_pd(p, v); }
            static V Broadcast(T x) { return _mm256_set1_pd(x); }
            static V Add(V a, V b) { return _mm256_add_pd(a, b); }
            static V Mul(V a, V b) { return _mm256_mul_pd(a, b); }
            static V Div(V a, V b) { return _mm256_div_pd(a, b); }
            static V Max(V a, V b) { return _mm256_max_pd(a, b); }
            static V Sqrt(V a) { return _mm256_sqrt_pd(a); }
            static V Abs(V a) { return _mm256_andnot_pd(Broadcast(-0.0), a); }
            static V And(V a, V b) { return _mm256_and_pd(a, b); }
            static V Greater(V a, V b) { return _mm256_cmp_pd(a, b, _CMP_GT_OQ); }
            static V Select(V mask, V yes, V no)
            {
                return _mm256_blendv_pd(no, yes, mask);
            }
            static V MultiplyAdd(V a, V b, V c)
            {
#if defined(LOOM_FMA)
                return _mm256_fmadd_pd(a, b, c);
#else
                return Add(Mul(a, b), c);
#endif
            }
        };
    }
}

#include "Simd.inl"
