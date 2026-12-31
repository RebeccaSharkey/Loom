// © 2025 Ctrl Alt Delete Games. All rights reserved.

#pragma once

#include "Scalar.h"
#include <cstddef>
#include <type_traits>
#include <utility>

namespace Loom
{
    namespace Math::Detail
    {
        template <typename T, size_t N>
        struct Components;
        template <typename T>
        struct Components<T, 2>
        {
            T X{}, Y{};
        };
        template <typename T>
        struct Components<T, 3>
        {
            T X{}, Y{}, Z{};
        };
        template <typename T>
        struct Components<T, 4>
        {
            T X{}, Y{}, Z{}, W{};
        };

        template <typename T, typename U>
        constexpr T ComponentCast(U value)
        {
            if constexpr (std::same_as<T, int32>)
            {
                if constexpr (std::floating_point<U>)
                {
                    if (IsNaN(value))
                    {
                        return 0;
                    }
                }
                constexpr int32 low = (std::numeric_limits<int32>::lowest)();
                constexpr int32 high = (std::numeric_limits<int32>::max)();
                if (value <= static_cast<U>(low))
                {
                    return low;
                }
                if (value >= static_cast<U>(high))
                {
                    return high;
                }
            }
            else if constexpr (sizeof(U) > sizeof(T) && std::floating_point<U>)
            {
                constexpr T limit = (std::numeric_limits<T>::max)();
                if (value > limit)
                {
                    return std::numeric_limits<T>::infinity();
                }
                if (value < -limit)
                {
                    return -std::numeric_limits<T>::infinity();
                }
            }
            return static_cast<T>(value);
        }
    } // namespace Math::Detail

    template <typename T, size_t N>
    struct TVector : Math::Detail::Components<T, N>
    {
        static_assert(std::floating_point<T> || std::same_as<int32, T>);
        using Real = std::conditional_t<std::integral<T>, float64, T>;
        using RealVector = TVector<Real, N>;

        constexpr TVector() = default;
        constexpr explicit TVector(T value)
        {
            this->X = this->Y = value;
            if constexpr (N >= 3)
            {
                this->Z = value;
            }
            if constexpr (N == 4)
            {
                this->W = value;
            }
        }
        constexpr TVector(T x, T y)
            requires(N == 2)
            : Math::Detail::Components<T, N>{x, y}
        {
        }
        constexpr TVector(T x, T y, T z)
            requires(N == 3)
            : Math::Detail::Components<T, N>{x, y, z}
        {
        }
        constexpr TVector(T x, T y, T z, T w)
            requires(N == 4)
            : Math::Detail::Components<T, N>{x, y, z, w}
        {
        }

        constexpr TVector(const TVector<T, N - 1>& v, T last)
            requires(N > 2)
        {
            for (size_t i = 0; i < N - 1; ++i)
            {
                (*this)[i] = v[i];
            }
            (*this)[N - 1] = last;
        }

        template <typename U, size_t M>
        constexpr explicit TVector(const TVector<U, M>& other)
            requires(M >= N)
        {
            for (size_t i = 0; i < N; ++i)
            {
                (*this)[i] = Math::Detail::ComponentCast<T>(other[i]);
            }
        }

        constexpr const T& operator[](size_t i) const
        {
            if (i == 0)
            {
                return this->X;
            }
            if (i == 1)
            {
                return this->Y;
            }
            if constexpr (N >= 3)
            {
                if (i == 2)
                {
                    return this->Z;
                }
            }
            if constexpr (N == 4)
            {
                if (i == 3)
                {
                    return this->W;
                }
            }
            throw std::out_of_range("Vector index");
        }

        constexpr T& operator[](size_t i) { return const_cast<T&>(std::as_const(*this)[i]); }

        static constexpr TVector Zero() { return {}; }
        static constexpr TVector One() { return TVector(T(1)); }
        static constexpr TVector Right() { return Axis(0); }
        static constexpr TVector Left() { return -Right(); }
        static constexpr TVector Up() { return Axis(1); }
        static constexpr TVector Down() { return -Up(); }
        static constexpr TVector Forward()
            requires(N >= 3)
        {
            return -Axis(2);
        }
        static constexpr TVector Backward()
            requires(N >= 3)
        {
            return Axis(2);
        }
        static constexpr TVector Axis(size_t i)
        {
            TVector result;
            result[i] = 1;
            return result;
        }

        constexpr bool operator==(const TVector& b) const
        {
            for (size_t i = 0; i < N; ++i)
            {
                if ((*this)[i] != b[i])
                {
                    return false;
                }
            }
            return true;
        }

        constexpr bool NearlyEquals(const TVector& b, Real tolerance = Math::Tolerance<Real>) const
        {
            for (size_t i = 0; i < N; ++i)
            {
                if (!Math::NearlyEqual<Real>((*this)[i], b[i], tolerance, tolerance))
                {
                    return false;
                }
            }
            return true;
        }

        constexpr bool IsFinite() const
        {
            if constexpr (std::floating_point<T>)
            {
                if (!Math::IsFinite(this->X) || !Math::IsFinite(this->Y))
                {
                    return false;
                }
                if constexpr (N >= 3)
                {
                    if (!Math::IsFinite(this->Z))
                    {
                        return false;
                    }
                }
                if constexpr (N == 4)
                {
                    if (!Math::IsFinite(this->W))
                    {
                        return false;
                    }
                }
            }
            return true;
        }

        constexpr TVector operator-() const { return Zero() - *this; }
        constexpr TVector operator+(const TVector& b) const
        {
            return Zip(b,
                       [](auto x, auto y)
                       {
                           return x + y;
                       });
        }
        constexpr TVector operator-(const TVector& b) const
        {
            return Zip(b,
                       [](auto x, auto y)
                       {
                           return x - y;
                       });
        }
        constexpr TVector operator*(const TVector& b) const
        {
            return Zip(b,
                       [](auto x, auto y)
                       {
                           return x * y;
                       });
        }
        constexpr TVector operator/(const TVector& b) const
        {
            return Zip(b,
                       [](auto x, auto y)
                       {
                           if (y == 0)
                           {
                               throw std::domain_error("Vector division by zero");
                           }
                           return x / y;
                       });
        }

        constexpr TVector operator+(T s) const { return *this + TVector(s); }
        constexpr TVector operator-(T s) const { return *this - TVector(s); }
        constexpr TVector operator*(T s) const { return *this * TVector(s); }
        constexpr TVector operator/(T s) const { return *this / TVector(s); }
        friend constexpr TVector operator+(T s, const TVector& v) { return v + s; }
        friend constexpr TVector operator-(T s, const TVector& v) { return TVector(s) - v; }
        friend constexpr TVector operator*(T s, const TVector& v) { return v * s; }
        friend constexpr TVector operator/(T s, const TVector& v) { return TVector(s) / v; }

        constexpr TVector& operator+=(const TVector& b) { return *this = *this + b; }
        constexpr TVector& operator-=(const TVector& b) { return *this = *this - b; }
        constexpr TVector& operator*=(const TVector& b) { return *this = *this * b; }
        constexpr TVector& operator/=(const TVector& b) { return *this = *this / b; }
        constexpr TVector& operator+=(T s) { return *this = *this + s; }
        constexpr TVector& operator-=(T s) { return *this = *this - s; }
        constexpr TVector& operator*=(T s) { return *this = *this * s; }
        constexpr TVector& operator/=(T s) { return *this = *this / s; }

        constexpr Real Dot(const TVector& b) const
        {
            Real sum = Real(this->X) * b.X + Real(this->Y) * b.Y;
            if constexpr (N >= 3)
            {
                sum += Real(this->Z) * b.Z;
            }
            if constexpr (N == 4)
            {
                sum += Real(this->W) * b.W;
            }
            return sum;
        }

        constexpr auto Cross(const TVector& b) const
            requires(N == 2 || N == 3)
        {
            const Real z = Real(this->X) * b.Y - Real(this->Y) * b.X;
            if constexpr (N == 2)
            {
                return z;
            }
            else
            {
                return RealVector(Real(this->Y) * b.Z - Real(this->Z) * b.Y, Real(this->Z) * b.X - Real(this->X) * b.Z,
                                  z);
            }
        }

        constexpr Real LengthSquared() const { return Dot(*this); }
        constexpr Real DistanceSquared(const TVector& b) const
        {
            return (RealVector(*this) - RealVector(b)).LengthSquared();
        }
        Real Distance(const TVector& b) const { return (RealVector(*this) - RealVector(b)).Length(); }

        Real Length() const
        {
            Real scale = MaxMagnitude();
            if (scale == 0 || !IsFinite())
            {
                return Math::Sqrt(LengthSquared());
            }
            return scale * Math::Sqrt((RealVector(*this) / scale).LengthSquared());
        }

        bool TryNormalize(RealVector& result, Real minimumLength = 0) const
        {
            if (!IsFinite() || !Math::IsFinite(minimumLength) || minimumLength < 0)
            {
                return false;
            }
            const Real scale = MaxMagnitude();
            if (scale == 0)
            {
                return false;
            }
            const RealVector scaled = RealVector(*this) / scale;
            const Real length = Math::Sqrt(scaled.LengthSquared());
            if (scale <= minimumLength / length)
            {
                return false;
            }
            result = scaled / length;
            return true;
        }

        RealVector Normalized(Real minimumLength = 0) const
        {
            RealVector result;
            TryNormalize(result, minimumLength);
            return result;
        }

        RealVector Project(const TVector& onto) const
        {
            const auto axis = onto.Normalized();
            return axis * RealVector(*this).Dot(axis);
        }
        RealVector Reject(const TVector& onto) const { return RealVector(*this) - Project(onto); }
        RealVector Reflect(const TVector& normal) const { return RealVector(*this) - 2 * Project(normal); }
        RealVector Slide(const TVector& normal) const { return Reject(normal); }

        TVector ApplyRadialDeadzone(T inner, T outer = 1) const
            requires(N == 2 && std::floating_point<T>)
        {
            if (!(inner >= 0 && inner < outer && outer <= 1))
            {
                throw std::domain_error("Invalid deadzone thresholds");
            }
            TVector unit;
            if (!TryNormalize(unit))
            {
                return {};
            }
            return unit * Math::Saturate((Length() - inner) / (outer - inner));
        }

        TVector ApplyAxialDeadzone(T inner, T outer = 1) const
            requires(N == 2 && std::floating_point<T>)
        {
            return {Math::ApplyAxialDeadzone(this->X, inner, outer), Math::ApplyAxialDeadzone(this->Y, inner, outer)};
        }

        constexpr RealVector Perpendicular() const
            requires(N == 2 || N == 3)
        {
            if constexpr (N == 2)
            {
                return {-Real(this->Y), Real(this->X)};
            }
            else
            {
                const auto v = RealVector(*this);
                const auto a = v.Abs();
                const size_t axis = a.X <= a.Y && a.X <= a.Z ? 0 : a.Y <= a.Z ? 1 : 2;
                return v.Cross(RealVector::Axis(axis));
            }
        }

        constexpr RealVector PerpendicularClockwise() const
            requires(N == 2)
        {
            return -Perpendicular();
        }

        bool OrthonormalBasis(RealVector& tangent, RealVector& bitangent) const
            requires(N == 3)
        {
            RealVector unit, perpendicular;
            if (!TryNormalize(unit) || !unit.Perpendicular().TryNormalize(perpendicular))
            {
                return false;
            }
            tangent = perpendicular;
            bitangent = unit.Cross(perpendicular);
            return true;
        }

        Real SignedAngle(const TVector& b) const
            requires(N == 2)
        {
            RealVector x, y;
            if (!TryNormalize(x) || !b.TryNormalize(y))
            {
                return 0;
            }
            return Math::Atan2(x.Cross(y), x.Dot(y));
        }

        RealVector Rotated(Real radians) const
            requires(N == 2)
        {
            const Real c = Math::Cos(radians), s = Math::Sin(radians);
            return {Real(this->X) * c - Real(this->Y) * s, Real(this->X) * s + Real(this->Y) * c};
        }

        static RealVector FromAngle(Real radians)
            requires(N == 2)
        {
            return {Math::Cos(radians), Math::Sin(radians)};
        }

        Real Heading() const
            requires(N == 2)
        {
            return Math::Atan2(Real(this->Y), Real(this->X));
        }

        RealVector ClampMagnitude(Real maximum) const
        {
            if (!(maximum >= 0) || !Math::IsFinite(maximum))
            {
                throw std::domain_error("Invalid maximum magnitude");
            }
            return Length() <= maximum ? RealVector(*this) : Normalized() * maximum;
        }

        bool IsNearlyZero(Real tolerance = Math::Tolerance<Real>) const
        {
            return Math::IsFinite(tolerance) && tolerance >= 0 && IsFinite() && Length() <= tolerance;
        }

        bool IsNormalized(Real tolerance = Math::Tolerance<Real>) const
        {
            return Math::IsFinite(tolerance) && tolerance >= 0 &&
                   Math::NearlyEqual(Length(), Real(1), tolerance, Real(0));
        }

        bool IsParallel(const TVector& b, Real tolerance = Math::Tolerance<Real>) const
        {
            RealVector x, y;
            return Math::IsFinite(tolerance) && tolerance >= 0 && TryNormalize(x) && b.TryNormalize(y) &&
                   Math::Abs(Math::Abs(x.Dot(y)) - 1) <= tolerance;
        }

        bool IsPerpendicular(const TVector& b, Real tolerance = Math::Tolerance<Real>) const
        {
            RealVector x, y;
            return Math::IsFinite(tolerance) && tolerance >= 0 && TryNormalize(x) && b.TryNormalize(y) &&
                   Math::Abs(x.Dot(y)) <= tolerance;
        }

        RealVector Floor() const
        {
            RealVector result;
            for (size_t i = 0; i < N; ++i)
            {
                result[i] = Math::Floor(Real((*this)[i]));
            }
            return result;
        }
        RealVector Ceil() const
        {
            RealVector result;
            for (size_t i = 0; i < N; ++i)
            {
                result[i] = Math::Ceil(Real((*this)[i]));
            }
            return result;
        }
        RealVector Round() const
        {
            RealVector result;
            for (size_t i = 0; i < N; ++i)
            {
                result[i] = Math::Round(Real((*this)[i]));
            }
            return result;
        }
        RealVector Snap(Real increment) const
        {
            RealVector result;
            for (size_t i = 0; i < N; ++i)
            {
                result[i] = Math::Snap(Real((*this)[i]), increment);
            }
            return result;
        }

        // eta = incident index / transmitted index. Return zero for total internal reflection.
        RealVector Refract(const TVector& normal, Real eta) const
        {
            RealVector i, n;
            if (!TryNormalize(i) || !normal.TryNormalize(n) || !Math::IsFinite(eta) || eta <= 0)
            {
                return {};
            }
            const Real cosTheta = Math::Clamp(i.Dot(n), Real(-1), Real(1));
            const RealVector tangent = (i - n * cosTheta) * eta;
            const Real k = 1 - tangent.LengthSquared();
            return k >= 0 ? tangent - n * Math::Sqrt(k) : RealVector{};
        }

        Real Angle(const TVector& b) const
        {
            RealVector x, y;
            if (!TryNormalize(x) || !b.TryNormalize(y))
            {
                return 0;
            }
            return 2 * Math::Atan2((x - y).Length(), (x + y).Length());
        }

        static constexpr RealVector Lerp(const TVector& a, const TVector& b, Real t)
        {
            RealVector result;
            for (size_t i = 0; i < N; ++i)
            {
                result[i] = Math::Lerp<Real>(a[i], b[i], t);
            }
            return result;
        }

        RealVector MoveTowards(const TVector& target, Real step) const
        {
            if (!(step > 0))
            {
                return RealVector(*this);
            }
            auto delta = RealVector(target) - RealVector(*this);
            if (!delta.IsFinite() && IsFinite() && target.IsFinite())
            {
                delta = RealVector(target) / 2 - RealVector(*this) / 2;
            }
            else if (delta.Length() <= step)
            {
                return RealVector(target);
            }
            return RealVector(*this) + delta.Normalized() * step;
        }

        static constexpr TVector Min(const TVector& a, const TVector& b)
        {
            return a.Zip(b,
                         [](auto x, auto y)
                         {
                             return Math::Min(x, y);
                         });
        }
        static constexpr TVector Max(const TVector& a, const TVector& b)
        {
            return a.Zip(b,
                         [](auto x, auto y)
                         {
                             return Math::Max(x, y);
                         });
        }
        constexpr TVector Clamp(const TVector& low, const TVector& high) const { return Min(Max(*this, low), high); }
        constexpr TVector Abs() const
        {
            TVector result;
            for (size_t i = 0; i < N; ++i)
            {
                result[i] = Math::Abs((*this)[i]);
            }
            return result;
        }

    private:
        constexpr Real MaxMagnitude() const
        {
            Real result = Math::Max(Math::Abs(Real(this->X)), Math::Abs(Real(this->Y)));
            if constexpr (N >= 3)
            {
                result = Math::Max(result, Math::Abs(Real(this->Z)));
            }
            if constexpr (N == 4)
            {
                result = Math::Max(result, Math::Abs(Real(this->W)));
            }
            return result;
        }

        template <typename Op>
        constexpr TVector Zip(const TVector& b, Op op) const
        {
            using Wide = std::conditional_t<std::integral<T>, int64, T>;
            const auto apply = [op](T x, T y)
            {
                return Math::Detail::ComponentCast<T>(op(Wide(x), Wide(y)));
            };
            TVector result;
            result.X = apply(this->X, b.X);
            result.Y = apply(this->Y, b.Y);
            if constexpr (N >= 3)
            {
                result.Z = apply(this->Z, b.Z);
            }
            if constexpr (N == 4)
            {
                result.W = apply(this->W, b.W);
            }
            return result;
        }
    };

    template <typename T>
    using TVector2 = TVector<T, 2>;
    using Vector2F = TVector2<float32>;
    using Vector2D = TVector2<float64>;
    using Vector2 = Vector2F;
    using IntVector2 = TVector2<int32>;

    template <typename T>
    using TVector3 = TVector<T, 3>;
    using Vector3F = TVector3<float32>;
    using Vector3D = TVector3<float64>;
    using Vector3 = Vector3F;
    using IntVector3 = TVector3<int32>;

    template <typename T>
    using TVector4 = TVector<T, 4>;
    using Vector4F = TVector4<float32>;
    using Vector4D = TVector4<float64>;
    using Vector4 = Vector4F;
    using IntVector4 = TVector4<int32>;
} // namespace Loom

namespace Loom::Math
{
    template <typename T, size_t N>
    constexpr auto Dot(const TVector<T, N>& a, const TVector<T, N>& b)
    {
        return a.Dot(b);
    }

    template <typename T, size_t N>
    constexpr auto Cross(const TVector<T, N>& a, const TVector<T, N>& b)
        requires(N == 2 || N == 3)
    {
        return a.Cross(b);
    }

    template <typename T, size_t N>
    constexpr auto LengthSquared(const TVector<T, N>& v)
    {
        return v.LengthSquared();
    }

    template <typename T, size_t N>
    auto Length(const TVector<T, N>& v)
    {
        return v.Length();
    }

    template <typename T, size_t N>
    constexpr auto DistanceSquared(const TVector<T, N>& a, const TVector<T, N>& b)
    {
        return a.DistanceSquared(b);
    }

    template <typename T, size_t N>
    auto Distance(const TVector<T, N>& a, const TVector<T, N>& b)
    {
        return a.Distance(b);
    }

    template <typename T, size_t N>
    auto Normalize(const TVector<T, N>& v, typename TVector<T, N>::Real minimumLength = 0)
    {
        return v.Normalized(minimumLength);
    }

    template <typename T, size_t N>
    bool TryNormalize(const TVector<T, N>& v, typename TVector<T, N>::RealVector& result,
                      typename TVector<T, N>::Real minimumLength = 0)
    {
        return v.TryNormalize(result, minimumLength);
    }

    template <typename T, size_t N>
    auto Project(const TVector<T, N>& v, const TVector<T, N>& axis)
    {
        return v.Project(axis);
    }

    template <typename T, size_t N>
    auto Reject(const TVector<T, N>& v, const TVector<T, N>& axis)
    {
        return v.Reject(axis);
    }

    template <typename T, size_t N>
    auto Reflect(const TVector<T, N>& v, const TVector<T, N>& normal)
    {
        return v.Reflect(normal);
    }

    template <typename T, size_t N>
    auto Refract(const TVector<T, N>& v, const TVector<T, N>& normal, typename TVector<T, N>::Real eta)
    {
        return v.Refract(normal, eta);
    }

    template <typename T, size_t N>
    auto Angle(const TVector<T, N>& a, const TVector<T, N>& b)
    {
        return a.Angle(b);
    }

    template <typename T, size_t N>
    constexpr auto Lerp(const TVector<T, N>& a, const TVector<T, N>& b, typename TVector<T, N>::Real t)
    {
        return TVector<T, N>::Lerp(a, b, t);
    }

    template <typename T, size_t N>
    auto MoveTowards(const TVector<T, N>& v, const TVector<T, N>& target, typename TVector<T, N>::Real step)
    {
        return v.MoveTowards(target, step);
    }

    template <typename T, size_t N>
    constexpr auto Min(const TVector<T, N>& a, const TVector<T, N>& b)
    {
        return TVector<T, N>::Min(a, b);
    }

    template <typename T, size_t N>
    constexpr auto Max(const TVector<T, N>& a, const TVector<T, N>& b)
    {
        return TVector<T, N>::Max(a, b);
    }

    template <typename T, size_t N>
    constexpr auto Clamp(const TVector<T, N>& v, const TVector<T, N>& low, const TVector<T, N>& high)
    {
        return v.Clamp(low, high);
    }

    template <typename T, size_t N>
    constexpr auto Abs(const TVector<T, N>& v)
    {
        return v.Abs();
    }

    template <typename T, size_t N>
    constexpr bool IsFinite(const TVector<T, N>& v)
    {
        return v.IsFinite();
    }

    template <typename T, size_t N>
    constexpr bool NearlyEqual(const TVector<T, N>& a, const TVector<T, N>& b,
                               typename TVector<T, N>::Real tolerance = Tolerance<typename TVector<T, N>::Real>)
    {
        return a.NearlyEquals(b, tolerance);
    }

    template <typename T, size_t N>
    auto Slide(const TVector<T, N>& v, const TVector<T, N>& normal)
    {
        return v.Slide(normal);
    }

    template <typename T, size_t N>
    constexpr auto Perpendicular(const TVector<T, N>& v)
        requires(N == 2 || N == 3)
    {
        return v.Perpendicular();
    }

    template <typename T>
    constexpr auto PerpendicularClockwise(const TVector<T, 2>& v)
    {
        return v.PerpendicularClockwise();
    }

    template <typename T>
    bool OrthonormalBasis(const TVector<T, 3>& v, typename TVector<T, 3>::RealVector& tangent,
                          typename TVector<T, 3>::RealVector& bitangent)
    {
        return v.OrthonormalBasis(tangent, bitangent);
    }

    template <typename T>
    auto SignedAngle(const TVector<T, 2>& v, const TVector<T, 2>& b)
    {
        return v.SignedAngle(b);
    }

    template <typename T>
    auto Rotated(const TVector<T, 2>& v, typename TVector<T, 2>::Real radians)
    {
        return v.Rotated(radians);
    }

    template <typename T>
    auto Heading(const TVector<T, 2>& v)
    {
        return v.Heading();
    }

    template <typename T, size_t N>
    auto ClampMagnitude(const TVector<T, N>& v, typename TVector<T, N>::Real maximum)
    {
        return v.ClampMagnitude(maximum);
    }

    template <typename T, size_t N>
    bool IsNearlyZero(const TVector<T, N>& v,
                      typename TVector<T, N>::Real tolerance = Tolerance<typename TVector<T, N>::Real>)
    {
        return v.IsNearlyZero(tolerance);
    }

    template <typename T, size_t N>
    bool IsNormalized(const TVector<T, N>& v,
                      typename TVector<T, N>::Real tolerance = Tolerance<typename TVector<T, N>::Real>)
    {
        return v.IsNormalized(tolerance);
    }

    template <typename T, size_t N>
    bool IsParallel(const TVector<T, N>& v, const TVector<T, N>& b,
                    typename TVector<T, N>::Real tolerance = Tolerance<typename TVector<T, N>::Real>)
    {
        return v.IsParallel(b, tolerance);
    }

    template <typename T, size_t N>
    bool IsPerpendicular(const TVector<T, N>& v, const TVector<T, N>& b,
                         typename TVector<T, N>::Real tolerance = Tolerance<typename TVector<T, N>::Real>)
    {
        return v.IsPerpendicular(b, tolerance);
    }

    template <typename T, size_t N>
    auto Floor(const TVector<T, N>& v)
    {
        return v.Floor();
    }

    template <typename T, size_t N>
    auto Ceil(const TVector<T, N>& v)
    {
        return v.Ceil();
    }

    template <typename T, size_t N>
    auto Round(const TVector<T, N>& v)
    {
        return v.Round();
    }

    template <typename T, size_t N>
    auto Snap(const TVector<T, N>& v, typename TVector<T, N>::Real increment)
    {
        return v.Snap(increment);
    }

    template <std::floating_point T>
    auto FromAngle(T radians)
    {
        return TVector2<T>::FromAngle(radians);
    }

    template <std::floating_point T>
    TVector2<T> ApplyAxialDeadzone(const TVector2<T>& value, std::type_identity_t<T> inner,
                                   std::type_identity_t<T> outer = 1)
    {
        return value.ApplyAxialDeadzone(inner, outer);
    }

    template <std::floating_point T>
    TVector2<T> ApplyRadialDeadzone(const TVector2<T>& v, std::type_identity_t<T> inner,
                                    std::type_identity_t<T> outer = 1)
    {
        return v.ApplyRadialDeadzone(inner, outer);
    }

    template <typename V>
    constexpr auto Zero() -> decltype(V::Zero())
    {
        return V::Zero();
    }
    template <typename V>
    constexpr auto One() -> decltype(V::One())
    {
        return V::One();
    }
    template <typename V>
    constexpr auto Axis(size_t i) -> decltype(V::Axis(i))
    {
        return V::Axis(i);
    }
    template <typename V>
    constexpr auto Right() -> decltype(V::Right())
    {
        return V::Right();
    }
    template <typename V>
    constexpr auto Left() -> decltype(V::Left())
    {
        return V::Left();
    }
    template <typename V>
    constexpr auto Up() -> decltype(V::Up())
    {
        return V::Up();
    }
    template <typename V>
    constexpr auto Down() -> decltype(V::Down())
    {
        return V::Down();
    }
    template <typename V>
    constexpr auto Forward() -> decltype(V::Forward())
    {
        return V::Forward();
    }
    template <typename V>
    constexpr auto Backward() -> decltype(V::Backward())
    {
        return V::Backward();
    }
} // namespace Loom::Math
