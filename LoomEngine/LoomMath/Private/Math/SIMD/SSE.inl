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
            using V = __m128;
            static V Load(const T* p) { return _mm_loadu_ps(p); }
            static void Store(T* p, V v) { _mm_storeu_ps(p, v); }
            static V Broadcast(T x) { return _mm_set1_ps(x); }
            static V Add(V a, V b) { return _mm_add_ps(a, b); }
            static V Mul(V a, V b) { return _mm_mul_ps(a, b); }
            static V Div(V a, V b) { return _mm_div_ps(a, b); }
            static V Max(V a, V b) { return _mm_max_ps(a, b); }
            static V Sqrt(V a) { return _mm_sqrt_ps(a); }
            static V Abs(V a) { return _mm_andnot_ps(Broadcast(-0.0f), a); }
            static V And(V a, V b) { return _mm_and_ps(a, b); }
            static V Greater(V a, V b) { return _mm_cmpgt_ps(a, b); }
            static V Select(V mask, V yes, V no)
            {
#if defined(LOOM_SSE41)
                return _mm_blendv_ps(no, yes, mask);
#else
                return _mm_or_ps(And(mask, yes), _mm_andnot_ps(mask, no));
#endif
            }
            static V MultiplyAdd(V a, V b, V c)
            {
                return Add(Mul(a, b), c);
            }
        };

        template<> struct Pack<float64>
        {
            using T = float64;
            using V = __m128d;
            static V Load(const T* p) { return _mm_loadu_pd(p); }
            static void Store(T* p, V v) { _mm_storeu_pd(p, v); }
            static V Broadcast(T x) { return _mm_set1_pd(x); }
            static V Add(V a, V b) { return _mm_add_pd(a, b); }
            static V Mul(V a, V b) { return _mm_mul_pd(a, b); }
            static V Div(V a, V b) { return _mm_div_pd(a, b); }
            static V Max(V a, V b) { return _mm_max_pd(a, b); }
            static V Sqrt(V a) { return _mm_sqrt_pd(a); }
            static V Abs(V a) { return _mm_andnot_pd(Broadcast(-0.0), a); }
            static V And(V a, V b) { return _mm_and_pd(a, b); }
            static V Greater(V a, V b) { return _mm_cmpgt_pd(a, b); }
            static V Select(V mask, V yes, V no)
            {
#if defined(LOOM_SSE41)
                return _mm_blendv_pd(no, yes, mask);
#else
                return _mm_or_pd(And(mask, yes), _mm_andnot_pd(mask, no));
#endif
            }
            static V MultiplyAdd(V a, V b, V c)
            {
                return Add(Mul(a, b), c);
            }
        };
    }
}

#include "Simd.inl"
