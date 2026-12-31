// © 2025 Ctrl Alt Delete Games. All rights reserved.

#pragma once

#include "Matrix.h"

namespace Loom
{
    template <std::floating_point T>
    struct TQuaternion
    {
        using V = TVector3<T>;
        using M = TMatrix3<T>;

        T X{}, Y{}, Z{}, W{1};

        constexpr TQuaternion() = default;
        constexpr TQuaternion(T x, T y, T z, T w) : X(x), Y(y), Z(z), W(w) {}
        constexpr TQuaternion(const V& v, T w) : TQuaternion(v.X, v.Y, v.Z, w) {}

        template <typename U>
        constexpr explicit TQuaternion(const TQuaternion<U>& q)
            : TQuaternion(V(q.VectorPart()), Math::Detail::ComponentCast<T>(q.W))
        {
        }

        static constexpr TQuaternion Identity() { return {}; }
        constexpr V VectorPart() const { return {X, Y, Z}; }
        constexpr bool operator==(const TQuaternion&) const = default;
        constexpr bool IsFinite() const { return VectorPart().IsFinite() && Math::IsFinite(W); }
        constexpr TQuaternion operator-() const { return {-X, -Y, -Z, -W}; }
        constexpr TQuaternion operator+(const TQuaternion& b) const { return {X + b.X, Y + b.Y, Z + b.Z, W + b.W}; }
        constexpr TQuaternion operator-(const TQuaternion& b) const { return *this + -b; }
        constexpr TQuaternion operator*(T s) const { return {X * s, Y * s, Z * s, W * s}; }
        friend constexpr TQuaternion operator*(T s, const TQuaternion& q) { return q * s; }
        constexpr TQuaternion operator/(T s) const
        {
            if (s == 0)
            {
                throw std::domain_error("Quaternion division by zero");
            }
            return {X / s, Y / s, Z / s, W / s};
        }
        constexpr TQuaternion operator*(const TQuaternion& b) const
        {
            V u = VectorPart(), v = b.VectorPart();
            return {W * v + b.W * u + u.Cross(v), W * b.W - u.Dot(v)};
        }
        constexpr TQuaternion& operator+=(const TQuaternion& b) { return *this = *this + b; }
        constexpr TQuaternion& operator-=(const TQuaternion& b) { return *this = *this - b; }
        constexpr TQuaternion& operator*=(const TQuaternion& b) { return *this = *this * b; }
        constexpr TQuaternion& operator*=(T s) { return *this = *this * s; }
        constexpr TQuaternion& operator/=(T s) { return *this = *this / s; }

        constexpr T Dot(const TQuaternion& b) const { return VectorPart().Dot(b.VectorPart()) + W * b.W; }
        constexpr T LengthSquared() const { return Dot(*this); }
        T Length() const { return TVector4<T>(VectorPart(), W).Length(); }
        constexpr TQuaternion Conjugate() const { return {-X, -Y, -Z, W}; }

        bool TryNormalize(TQuaternion& result) const
        {
            TVector4<T> unit;
            if (!TVector4<T>(VectorPart(), W).TryNormalize(unit))
            {
                return false;
            }
            result = {unit.X, unit.Y, unit.Z, unit.W};
            return true;
        }
        TQuaternion Normalized() const
        {
            TQuaternion unit;
            if (!TryNormalize(unit))
            {
                throw std::domain_error("Invalid quaternion");
            }
            return unit;
        }

        TQuaternion Inverse() const
        {
            const T scale = Math::Max(Math::Max(Math::Abs(X), Math::Abs(Y)), Math::Max(Math::Abs(Z), Math::Abs(W)));
            if (scale == 0 || !IsFinite())
            {
                throw std::domain_error("Invalid quaternion");
            }
            TQuaternion q = *this / scale;
            auto inverse = (q.Conjugate() / q.LengthSquared()) / scale;
            if (!inverse.IsFinite())
            {
                throw std::domain_error("Quaternion inverse out of range");
            }
            return inverse;
        }

        bool SameRotation(const TQuaternion& b, T tolerance = Math::Tolerance<T>) const
        {
            TQuaternion u, v;
            if (!TryNormalize(u) || !b.TryNormalize(v))
            {
                return false;
            }
            return (u.Dot(v) < 0 ? u + v : u - v).Length() <= tolerance;
        }

        static TQuaternion FromAxisAngle(const V& axis, T radians)
        {
            V n;
            if (!axis.TryNormalize(n) || !Math::IsFinite(radians))
            {
                throw std::domain_error("Invalid axis or angle");
            }
            return {n * Math::Sin(radians / 2), Math::Cos(radians / 2)};
        }
        void ToAxisAngle(V& axis, T& radians) const
        {
            auto q = Normalized();
            if (q.W < 0)
            {
                q = -q;
            }
            const V v = q.VectorPart();
            radians = 2 * Math::Atan2(v.Length(), q.W);
            if (!v.TryNormalize(axis))
            {
                axis = V::Right();
            }
        }

        // Extrinsic X then Y then Z.
        static TQuaternion FromEuler(const V& radians)
        {
            return FromAxisAngle(V::Backward(), radians.Z) * FromAxisAngle(V::Up(), radians.Y) *
                   FromAxisAngle(V::Right(), radians.X);
        }
        V ToEuler() const
        {
            const M m = ToMatrix();
            const T cosY = std::hypot(m(0, 0), m(1, 0));
            const T y = Math::Atan2(-m(2, 0), cosY);
            if (cosY <= Math::Tolerance<T>)
            {
                return {0, y, Math::Atan2(-m(0, 1), m(1, 1))};
            }
            return {Math::Atan2(m(2, 1), m(2, 2)), y, Math::Atan2(m(1, 0), m(0, 0))};
        }

        M ToMatrix() const
        {
            auto [x, y, z, w] = Normalized();
            return M({V(1 - 2 * (y * y + z * z), 2 * (x * y + w * z), 2 * (x * z - w * y)),
                      V(2 * (x * y - w * z), 1 - 2 * (x * x + z * z), 2 * (y * z + w * x)),
                      V(2 * (x * z + w * y), 2 * (y * z - w * x), 1 - 2 * (x * x + y * y))});
        }

        static bool TryFromMatrix(const M& m, TQuaternion& result, T tolerance = Math::Tolerance<T>)
        {
            if (!m.IsFinite() || !Math::IsFinite(tolerance) || tolerance < 0 ||
                !(m.Transposed() * m).NearlyEquals(M{}, tolerance) || !(m.Determinant() > 0))
            {
                return false;
            }

            // Pick a large component before dividing, including for half turns.
            const T trace = m(0, 0) + m(1, 1) + m(2, 2);
            TQuaternion q;
            if (trace > 0)
            {
                const T s = 2 * Math::Sqrt(1 + trace);
                q = {(m(2, 1) - m(1, 2)) / s, (m(0, 2) - m(2, 0)) / s, (m(1, 0) - m(0, 1)) / s, s / 4};
            }
            else
            {
                size_t i = m(1, 1) > m(0, 0) ? 1 : 0;
                if (m(2, 2) > m(i, i))
                {
                    i = 2;
                }
                const size_t j = (i + 1) % 3, k = (i + 2) % 3;
                const T s = 2 * Math::Sqrt(1 + 2 * m(i, i) - trace);
                V v;
                v[i] = s / 4;
                v[j] = (m(j, i) + m(i, j)) / s;
                v[k] = (m(k, i) + m(i, k)) / s;
                q = {v, (m(k, j) - m(j, k)) / s};
            }
            return q.TryNormalize(result);
        }

        static TQuaternion FromMatrix(const M& m)
        {
            TQuaternion q;
            if (!TryFromMatrix(m, q))
            {
                throw std::domain_error("Expected a proper rotation matrix");
            }
            return q;
        }

        V Rotate(const V& v) const
        {
            const TQuaternion q = Normalized();
            const V u = q.VectorPart();
            const V t = 2 * u.Cross(v);
            return v + q.W * t + u.Cross(t);
        }

        static TQuaternion Lerp(const TQuaternion& a, const TQuaternion& b, T t)
        {
            return {Math::Lerp(a.X, b.X, t), Math::Lerp(a.Y, b.Y, t), Math::Lerp(a.Z, b.Z, t), Math::Lerp(a.W, b.W, t)};
        }
        static TQuaternion Nlerp(TQuaternion a, TQuaternion b, T t)
        {
            a = a.Normalized();
            b = b.Normalized();
            return Lerp(a, a.Dot(b) < 0 ? -b : b, t).Normalized();
        }
        static TQuaternion Slerp(TQuaternion a, TQuaternion b, T t)
        {
            a = a.Normalized();
            b = b.Normalized();
            T dot = a.Dot(b);
            if (dot < 0)
            {
                b = -b;
                dot = -dot;
            }
            if (dot >= 1 - Math::Tolerance<T>)
            {
                return Lerp(a, b, t).Normalized();
            }
            const T angle = Math::Acos(dot);
            return (Math::Sin((1 - t) * angle) * a + Math::Sin(t * angle) * b).Normalized();
        }

        static TQuaternion Between(const V& from, const V& to)
        {
            V a, b;
            if (!from.TryNormalize(a) || !to.TryNormalize(b))
            {
                throw std::domain_error("Invalid direction");
            }
            const V axis = a.Cross(b);
            const T sine = axis.Length(), cosine = a.Dot(b);
            if (sine > Math::Tolerance<T>)
            {
                return FromAxisAngle(axis, Math::Atan2(sine, cosine));
            }
            if (cosine >= 0)
            {
                return Identity();
            }
            const V basis = Math::Abs(a.X) < T(0.8) ? V::Right() : V::Up();
            return {a.Cross(basis).Normalized(), 0};
        }
    };

    using QuaternionF = TQuaternion<float32>;
    using QuaternionD = TQuaternion<float64>;
    using Quaternion = QuaternionF;
} // namespace Loom

namespace Loom::Math
{
    template <std::floating_point T>
    constexpr T Dot(const TQuaternion<T>& a, const TQuaternion<T>& b)
    {
        return a.Dot(b);
    }

    template <std::floating_point T>
    constexpr auto VectorPart(const TQuaternion<T>& q)
    {
        return q.VectorPart();
    }

    template <std::floating_point T>
    constexpr bool IsFinite(const TQuaternion<T>& q)
    {
        return q.IsFinite();
    }

    template <std::floating_point T>
    constexpr T LengthSquared(const TQuaternion<T>& q)
    {
        return q.LengthSquared();
    }

    template <std::floating_point T>
    T Length(const TQuaternion<T>& q)
    {
        return q.Length();
    }

    template <std::floating_point T>
    auto Normalize(const TQuaternion<T>& q)
    {
        return q.Normalized();
    }

    template <std::floating_point T>
    bool TryNormalize(const TQuaternion<T>& q, TQuaternion<T>& result)
    {
        return q.TryNormalize(result);
    }

    template <std::floating_point T>
    constexpr auto Conjugate(const TQuaternion<T>& q)
    {
        return q.Conjugate();
    }

    template <std::floating_point T>
    auto Inverse(const TQuaternion<T>& q)
    {
        return q.Inverse();
    }

    template <std::floating_point T>
    bool SameRotation(const TQuaternion<T>& a, const TQuaternion<T>& b,
                      std::type_identity_t<T> tolerance = Tolerance<T>)
    {
        return a.SameRotation(b, tolerance);
    }

    template <std::floating_point T>
    auto FromAxisAngle(const TVector3<T>& axis, std::type_identity_t<T> radians)
    {
        return TQuaternion<T>::FromAxisAngle(axis, radians);
    }

    template <std::floating_point T>
    void ToAxisAngle(const TQuaternion<T>& q, TVector3<T>& axis, T& radians)
    {
        q.ToAxisAngle(axis, radians);
    }

    template <std::floating_point T>
    auto FromEuler(const TVector3<T>& radians)
    {
        return TQuaternion<T>::FromEuler(radians);
    }

    template <std::floating_point T>
    auto ToEuler(const TQuaternion<T>& q)
    {
        return q.ToEuler();
    }

    template <std::floating_point T>
    auto ToMatrix(const TQuaternion<T>& q)
    {
        return q.ToMatrix();
    }

    template <std::floating_point T>
    auto FromMatrix(const TMatrix3<T>& m)
    {
        return TQuaternion<T>::FromMatrix(m);
    }

    template <std::floating_point T>
    bool TryFromMatrix(const TMatrix3<T>& m, TQuaternion<T>& result, std::type_identity_t<T> tolerance = Tolerance<T>)
    {
        return TQuaternion<T>::TryFromMatrix(m, result, tolerance);
    }

    template <std::floating_point T>
    auto Rotate(const TQuaternion<T>& q, const typename TQuaternion<T>::V& v)
    {
        return q.Rotate(v);
    }

    template <std::floating_point T>
    auto Lerp(const TQuaternion<T>& a, const TQuaternion<T>& b, std::type_identity_t<T> t)
    {
        return TQuaternion<T>::Lerp(a, b, t);
    }

    template <std::floating_point T>
    auto Nlerp(const TQuaternion<T>& a, const TQuaternion<T>& b, std::type_identity_t<T> t)
    {
        return TQuaternion<T>::Nlerp(a, b, t);
    }

    template <std::floating_point T>
    auto Slerp(const TQuaternion<T>& a, const TQuaternion<T>& b, std::type_identity_t<T> t)
    {
        return TQuaternion<T>::Slerp(a, b, t);
    }

    template <std::floating_point T>
    auto Between(const TVector3<T>& from, const TVector3<T>& to)
    {
        return TQuaternion<T>::Between(from, to);
    }
} // namespace Loom::Math
