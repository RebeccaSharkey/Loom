// © 2025 Ctrl Alt Delete Games. All rights reserved.

#pragma once

#include "ScalarTypes.h"
#include <cmath>
#include <concepts>
#include <limits>
#include <numbers>
#include <stdexcept>
#include <type_traits>

namespace Loom::Math
{
    template <std::floating_point T>
    inline constexpr T Pi = std::numbers::pi_v<T>;
    template <std::floating_point T>
    inline constexpr T TwoPi = 2 * Pi<T>;
    template <std::floating_point T>
    inline constexpr T HalfPi = Pi<T> / 2;
    template <std::floating_point T>
    inline constexpr T E = std::numbers::e_v<T>;
    template <std::floating_point T>
    inline constexpr T Epsilon = std::numeric_limits<T>::epsilon();
    template <std::floating_point T>
    inline constexpr T Tolerance = 16 * Epsilon<T>;

    template <typename T>
    constexpr T Min(T a, T b)
    {
        return b < a ? b : a;
    }
    template <typename T>
    constexpr T Max(T a, T b)
    {
        return a < b ? b : a;
    }
    template <typename T>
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

    template <std::floating_point T>
    constexpr bool IsNaN(T x)
    {
        return x != x;
    }
    template <std::floating_point T>
    constexpr bool IsInfinity(T x)
    {
        return Abs(x) == std::numeric_limits<T>::infinity();
    }
    template <std::floating_point T>
    constexpr bool IsFinite(T x)
    {
        return !IsNaN(x) && !IsInfinity(x);
    }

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

    template <std::floating_point T>
    constexpr T Saturate(T x)
    {
        return Clamp(x, T(0), T(1));
    }
    template <std::floating_point T>
    constexpr T Lerp(T a, T b, T t)
    {
        return std::lerp(a, b, t);
    }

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

    template <std::floating_point T>
    constexpr T Radians(T degrees)
    {
        return degrees * (Pi<T> / 180);
    }
    template <std::floating_point T>
    constexpr T Degrees(T radians)
    {
        return radians * (180 / Pi<T>);
    }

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

    template <std::floating_point T>
    T Round(T x)
    {
        return std::round(x);
    }
    template <std::floating_point T>
    T Floor(T x)
    {
        return std::floor(x);
    }
    template <std::floating_point T>
    T Ceil(T x)
    {
        return std::ceil(x);
    }
    template <std::floating_point T>
    T Sin(T x)
    {
        return std::sin(x);
    }
    template <std::floating_point T>
    T Cos(T x)
    {
        return std::cos(x);
    }
    template <std::floating_point T>
    T Tan(T x)
    {
        return std::tan(x);
    }
    template <std::floating_point T>
    T Asin(T x)
    {
        return std::asin(x);
    }
    template <std::floating_point T>
    T Acos(T x)
    {
        return std::acos(x);
    }
    template <std::floating_point T>
    T Atan(T x)
    {
        return std::atan(x);
    }
    template <std::floating_point T>
    T Atan2(T y, T x)
    {
        return std::atan2(y, x);
    }
    template <std::floating_point T>
    T Sqrt(T x)
    {
        return std::sqrt(x);
    }
    template <std::floating_point T>
    T ReciprocalSqrt(T x)
    {
        return x == 0 ? std::numeric_limits<T>::infinity() : 1 / Sqrt(x);
    }
    template <std::floating_point T>
    T Pow(T x, T exponent)
    {
        return std::pow(x, exponent);
    }
    template <std::floating_point T>
    T Exp(T x)
    {
        return std::exp(x);
    }
    template <std::floating_point T>
    T Log(T x)
    {
        return std::log(x);
    }
    template <std::floating_point T>
    T Log2(T x)
    {
        return std::log2(x);
    }
    template <std::floating_point T>
    T Log10(T x)
    {
        return std::log10(x);
    }

    template <typename T>
    constexpr int32 Sign(T x)
    {
        return (T(0) < x) - (x < T(0));
    }

    template <std::floating_point T>
    T Fract(T x)
    {
        return x - Floor(x);
    }

    template <std::floating_point T>
    T Mod(T x, T modulus)
    {
        if (!(modulus > 0) || !IsFinite(modulus))
        {
            throw std::domain_error("Modulo requires a finite positive modulus");
        }
        const T r = std::fmod(x, modulus);
        const T result = r < 0 ? r + modulus : r;
        return result == modulus ? T(0) : result;
    }

    template <std::signed_integral T>
    constexpr T Mod(T x, T modulus)
    {
        if (modulus <= 0)
        {
            throw std::domain_error("Modulo requires a positive modulus");
        }
        const T r = x % modulus;
        return r < 0 ? r + modulus : r;
    }

    template <std::floating_point T>
    constexpr T MoveTowards(T current, T target, T step)
    {
        if (!(step > 0))
        {
            return current;
        }
        if (current < target)
        {
            return Min(current + step, target);
        }
        return Max(current - step, target);
    }

    template <std::floating_point T>
    T DeltaAngle(T from, T to)
    {
        return WrapRadians(WrapRadians(to) - WrapRadians(from));
    }

    template <std::floating_point T>
    T LerpAngle(T from, T to, T t)
    {
        if (t == 0)
        {
            return WrapRadians(from);
        }
        if (t == 1)
        {
            return WrapRadians(to);
        }
        const T wrappedFrom = WrapRadians(from);
        return WrapRadians(wrappedFrom + DeltaAngle(wrappedFrom, to) * t);
    }

    template <std::floating_point T>
    T MoveTowardsAngle(T current, T target, T step)
    {
        const T delta = DeltaAngle(current, target);
        return WrapRadians(WrapRadians(current) + MoveTowards(T(0), delta, step));
    }

    template <std::floating_point T>
    T PingPong(T x, T length)
    {
        if (!(length > 0) || !IsFinite(length + length))
        {
            throw std::domain_error("Invalid ping-pong length");
        }
        return length - Abs(Mod(x, length + length) - length);
    }

    template <std::floating_point T>
    T Snap(T x, T increment)
    {
        if (!(increment > 0) || !IsFinite(increment))
        {
            throw std::domain_error("Snap increment must be finite and positive");
        }
        return Round(x / increment) * increment;
    }

    template <std::floating_point T>
    constexpr T SmootherStep(T a, T b, T x)
    {
        const T t = Saturate(InverseLerp(a, b, x));
        return t * t * t * (t * (6 * t - 15) + 10);
    }

    namespace Detail
    {
        template <std::floating_point T>
        void ValidateDeadzoneThresholds(T inner, T outer)
        {
            if (!(inner >= 0 && inner < outer) || !IsFinite(outer))
            {
                throw std::domain_error("Invalid deadzone thresholds");
            }
        }
    } // namespace Detail

    template <std::floating_point T>
    T ApplyAxialDeadzone(T value, std::type_identity_t<T> inner, std::type_identity_t<T> outer = 1)
    {
        Detail::ValidateDeadzoneThresholds(inner, outer);
        if (!IsFinite(value))
        {
            return 0;
        }
        return T(Sign(value)) * Saturate((Abs(value) - inner) / (outer - inner));
    }
} // namespace Loom::Math
