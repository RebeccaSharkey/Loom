// © 2025 Ctrl Alt Delete Games. All rights reserved.

#pragma once

#include "ScalarTypes.h"
#include <cmath>
#include <concepts>
#include <limits>
#include <numbers>
#include <stdexcept>

namespace Loom::Math
{
    template<std::floating_point T> inline constexpr T Pi = std::numbers::pi_v<T>;
    template<std::floating_point T> inline constexpr T TwoPi = 2 * Pi<T>;
    template<std::floating_point T> inline constexpr T HalfPi = Pi<T> / 2;
    template<std::floating_point T> inline constexpr T E = std::numbers::e_v<T>;
    template<std::floating_point T> inline constexpr T Epsilon = std::numeric_limits<T>::epsilon();
    template<std::floating_point T> inline constexpr T Tolerance = 16 * Epsilon<T>;

    template<typename T> constexpr T Min(T a, T b) { return b < a ? b : a; }
    template<typename T> constexpr T Max(T a, T b) { return a < b ? b : a; }
    template<typename T>
    constexpr T Clamp(T x, T low, T high)
    {
        return Min(Max(x, low), high);
    }

    template <typename T>
    constexpr T Abs(T x)
    {
        if constexpr (std::signed_integral<T>)
        {
            if (x == (std::numeric_limits<T>::lowest)())
            {
                return (std::numeric_limits<T>::max)();
            }
        }
        return x == 0 ? T(0) : x < 0 ? -x : x;
    }

    template<std::floating_point T> constexpr bool IsNaN(T x) { return x != x; }
    template<std::floating_point T> constexpr bool IsInfinity(T x) { return Abs(x) == std::numeric_limits<T>::infinity(); }
    template<std::floating_point T> constexpr bool IsFinite(T x) { return !IsNaN(x) && !IsInfinity(x); }

    template <std::floating_point T>
    constexpr bool NearlyEqual(T a, T b, T absolute = Tolerance<T>, T relative = Tolerance<T>)
    {
        if (a == b)
        {
            return true;
        }
        if (!IsFinite(a) || !IsFinite(b))
        {
            return false;
        }
        return Abs(a - b) <= Max(absolute, relative * Max(Abs(a), Abs(b)));
    }

    template<std::floating_point T> constexpr T Saturate(T x) { return Clamp(x, T(0), T(1)); }
    template<std::floating_point T> constexpr T Lerp(T a, T b, T t) { return std::lerp(a, b, t); }

    template <std::floating_point T>
    constexpr T InverseLerp(T a, T b, T x)
    {
        if (a == b)
        {
            return 0;
        }
        // Scale opposite, large endpoints before forming their difference.
        constexpr T halfMax = (std::numeric_limits<T>::max)() / 2;
        if (((a < 0) != (b < 0) && Max(Abs(a), Abs(b)) > halfMax) ||
            ((a < 0) != (x < 0) && Max(Abs(a), Abs(x)) > halfMax && Abs(b - a) > 1))
        {
            return (x / 2 - a / 2) / (b / 2 - a / 2);
        }
        return (x - a) / (b - a);
    }

    template <std::floating_point T>
    constexpr T Remap(T x, T a, T b, T low, T high)
    {
        return Lerp(low, high, InverseLerp(a, b, x));
    }

    template <std::floating_point T>
    constexpr T SmoothStep(T a, T b, T x)
    {
        T t = Saturate(InverseLerp(a, b, x));
        return t * t * (3 - 2 * t);
    }

    template<std::floating_point T> constexpr T Radians(T degrees) { return degrees * (Pi<T> / 180); }
    template<std::floating_point T> constexpr T Degrees(T radians) { return radians * (180 / Pi<T>); }

    template <std::floating_point T>
    T WrapRadians(T radians)
    {
        T r = std::remainder(radians, TwoPi<T>);
        return r == Pi<T> ? -Pi<T> : r;
    }

    template <std::floating_point T>
    T WrapDegrees(T degrees)
    {
        T r = std::remainder(degrees, T(360));
        return r == 180 ? T(-180) : r;
    }

    template<std::floating_point T> T Round(T x) { return std::round(x); }
    template<std::floating_point T> T Floor(T x) { return std::floor(x); }
    template<std::floating_point T> T Ceil(T x) { return std::ceil(x); }
    template<std::floating_point T> T Sin(T x) { return std::sin(x); }
    template<std::floating_point T> T Cos(T x) { return std::cos(x); }
    template<std::floating_point T> T Tan(T x) { return std::tan(x); }
    template<std::floating_point T> T Asin(T x) { return std::asin(x); }
    template<std::floating_point T> T Acos(T x) { return std::acos(x); }
    template<std::floating_point T> T Atan(T x) { return std::atan(x); }
    template<std::floating_point T> T Atan2(T y, T x) { return std::atan2(y, x); }
    template<std::floating_point T> T Sqrt(T x) { return std::sqrt(x); }
    template<std::floating_point T> T ReciprocalSqrt(T x)
    {
        return x == 0 ? std::numeric_limits<T>::infinity() : 1 / Sqrt(x);
    }
    template<std::floating_point T> T Pow(T x, T exponent) { return std::pow(x, exponent); }
    template<std::floating_point T> T Exp(T x) { return std::exp(x); }
    template<std::floating_point T> T Log(T x) { return std::log(x); }
    template<std::floating_point T> T Log2(T x) { return std::log2(x); }
    template<std::floating_point T> T Log10(T x) { return std::log10(x); }
}
