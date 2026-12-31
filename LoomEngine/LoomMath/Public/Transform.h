// © 2025 Ctrl Alt Delete Games. All rights reserved.

#pragma once

#include "Quaternion.h"

namespace Loom
{
    template <std::floating_point T>
    struct TTransform2
    {
        using V = TVector2<T>;
        using M = TMatrix3<T>;

        V Position{};
        T Rotation{};
        V Scale = V::One();

        constexpr TTransform2() = default;
        constexpr TTransform2(const V& position, T rotation, const V& scale = V::One())
            : Position(position), Rotation(rotation), Scale(scale)
        {
        }
        template <typename U>
        constexpr explicit TTransform2(const TTransform2<U>& other)
            : Position(other.Position), Rotation(Math::Detail::ComponentCast<T>(other.Rotation)), Scale(other.Scale)
        {
        }

        static constexpr TTransform2 Identity() { return {}; }
        constexpr bool operator==(const TTransform2&) const = default;
        constexpr bool IsFinite() const { return Position.IsFinite() && Math::IsFinite(Rotation) && Scale.IsFinite(); }
        V TransformDirection(const V& local) const { return (Scale * local).Rotated(Rotation); }
        V TransformPoint(const V& local) const { return Position + TransformDirection(local); }
        V InverseTransformDirection(const V& world) const { return world.Rotated(-Rotation) / Scale; }
        V InverseTransformPoint(const V& world) const { return InverseTransformDirection(world - Position); }
        M ToMatrix() const { return M::Compose2D(Position, Rotation, Scale); }
        M ToWorldSpace(const TTransform2& local) const { return ToMatrix() * local.ToMatrix(); }
        M ToLocalSpace(const TTransform2& world) const { return ToMatrix().Inverse() * world.ToMatrix(); }
        static bool TryFromMatrix(const M& m, TTransform2& result, T tolerance = Math::Tolerance<T>)
        {
            TTransform2 value;
            if (!m.TryDecompose2D(value.Position, value.Rotation, value.Scale, tolerance))
            {
                return false;
            }
            result = value;
            return true;
        }
        bool TryCompose(const TTransform2& local, TTransform2& result, T tolerance = Math::Tolerance<T>) const
        {
            return IsFinite() && local.IsFinite() && TryFromMatrix(ToWorldSpace(local), result, tolerance);
        }
        bool TryInverse(TTransform2& result, T tolerance = Math::Tolerance<T>) const
        {
            M inverse;
            return IsFinite() && ToMatrix().TryInverse(inverse, tolerance) && TryFromMatrix(inverse, result, tolerance);
        }
    };

    using Transform2F = TTransform2<float32>;
    using Transform2D = TTransform2<float64>;
    using Transform2 = Transform2F;

    template <std::floating_point T>
    struct TTransform3
    {
        using V = TVector3<T>;
        using Q = TQuaternion<T>;
        using M = TMatrix4<T>;

        V Position{};
        Q Rotation{};
        V Scale = V::One();

        constexpr TTransform3() = default;
        constexpr TTransform3(const V& position, const Q& rotation, const V& scale = V::One())
            : Position(position), Rotation(rotation), Scale(scale)
        {
        }
        template <typename U>
        constexpr explicit TTransform3(const TTransform3<U>& other)
            : Position(other.Position), Rotation(other.Rotation), Scale(other.Scale)
        {
        }

        static constexpr TTransform3 Identity() { return {}; }
        constexpr bool operator==(const TTransform3&) const = default;
        constexpr bool IsFinite() const { return Position.IsFinite() && Rotation.IsFinite() && Scale.IsFinite(); }

        V TransformPoint(const V& local) const { return Position + TransformDirection(local); }
        V TransformDirection(const V& local) const { return Rotation.Rotate(Scale * local); }
        V InverseTransformPoint(const V& world) const { return InverseTransformDirection(world - Position); }
        V InverseTransformDirection(const V& world) const { return Rotation.Conjugate().Rotate(world) / Scale; }

        M ToMatrix() const
        {
            auto basis = Rotation.ToMatrix();
            M result;
            for (size_t i = 0; i < 3; ++i)
            {
                result[i] = TVector4<T>(basis[i] * Scale[i], 0);
            }
            result[3] = TVector4<T>(Position, 1);
            return result;
        }

        static bool TryFromMatrix(const M& m, TTransform3& result, T tolerance = Math::Tolerance<T>)
        {
            if (!m.IsFinite() || m[0].W != 0 || m[1].W != 0 || m[2].W != 0 || m[3].W != 1)
            {
                return false;
            }
            TMatrix3<T> basis;
            V scale;
            for (size_t i = 0; i < 3; ++i)
            {
                V axis(m[i]);
                scale[i] = axis.Length();
                if (!Math::IsFinite(scale[i]) || !axis.TryNormalize(basis[i]))
                {
                    return false;
                }
            }
            if (basis.Determinant() < 0)
            {
                basis[0] = -basis[0];
                scale.X = -scale.X;
            }
            Q rotation;
            if (!Q::TryFromMatrix(basis, rotation, tolerance))
            {
                return false;
            }
            result = TTransform3(V(m[3]), rotation, scale);
            return true;
        }

        // Matrix results preserve shear. Checked TRS operations reject it.
        M ToWorldSpace(const TTransform3& local) const { return ToMatrix() * local.ToMatrix(); }
        M ToLocalSpace(const TTransform3& world) const { return ToMatrix().Inverse() * world.ToMatrix(); }

        bool TryCompose(const TTransform3& local, TTransform3& result, T tolerance = Math::Tolerance<T>) const
        {
            Q unit;
            if (!Rotation.TryNormalize(unit) || !local.Rotation.TryNormalize(unit))
            {
                return false;
            }
            return TryFromMatrix(ToWorldSpace(local), result, tolerance);
        }
        bool TryInverse(TTransform3& result, T tolerance = Math::Tolerance<T>) const
        {
            Q unit;
            M inverse;
            return Rotation.TryNormalize(unit) && ToMatrix().TryInverse(inverse, tolerance) &&
                   TryFromMatrix(inverse, result, tolerance);
        }
    };

    using Transform3F = TTransform3<float32>;
    using Transform3D = TTransform3<float64>;
    using Transform3 = Transform3F;
    using Transform = Transform3;
} // namespace Loom

namespace Loom::Math
{
    template <std::floating_point T>
    constexpr bool IsFinite(const TTransform3<T>& transform)
    {
        return transform.IsFinite();
    }

    template <std::floating_point T>
    auto TransformPoint(const TTransform3<T>& transform, const typename TTransform3<T>::V& point)
    {
        return transform.TransformPoint(point);
    }

    template <std::floating_point T>
    auto TransformDirection(const TTransform3<T>& transform, const typename TTransform3<T>::V& direction)
    {
        return transform.TransformDirection(direction);
    }

    template <std::floating_point T>
    auto InverseTransformPoint(const TTransform3<T>& transform, const typename TTransform3<T>::V& point)
    {
        return transform.InverseTransformPoint(point);
    }

    template <std::floating_point T>
    auto InverseTransformDirection(const TTransform3<T>& transform, const typename TTransform3<T>::V& direction)
    {
        return transform.InverseTransformDirection(direction);
    }

    template <std::floating_point T>
    auto ToMatrix(const TTransform3<T>& transform)
    {
        return transform.ToMatrix();
    }

    template <std::floating_point T>
    bool TryFromMatrix(const TMatrix4<T>& m, TTransform3<T>& result, std::type_identity_t<T> tolerance = Tolerance<T>)
    {
        return TTransform3<T>::TryFromMatrix(m, result, tolerance);
    }

    template <std::floating_point T>
    auto ToWorldSpace(const TTransform3<T>& parent, const TTransform3<T>& local)
    {
        return parent.ToWorldSpace(local);
    }

    template <std::floating_point T>
    auto ToLocalSpace(const TTransform3<T>& parent, const TTransform3<T>& world)
    {
        return parent.ToLocalSpace(world);
    }

    template <std::floating_point T>
    bool TryCompose(const TTransform3<T>& parent, const TTransform3<T>& local, TTransform3<T>& result,
                    std::type_identity_t<T> tolerance = Tolerance<T>)
    {
        return parent.TryCompose(local, result, tolerance);
    }

    template <std::floating_point T>
    bool TryInverse(const TTransform3<T>& transform, TTransform3<T>& result,
                    std::type_identity_t<T> tolerance = Tolerance<T>)
    {
        return transform.TryInverse(result, tolerance);
    }
    template <std::floating_point T>
    constexpr bool IsFinite(const TTransform2<T>& transform)
    {
        return transform.IsFinite();
    }

    template <std::floating_point T>
    auto TransformPoint(const TTransform2<T>& transform, const typename TTransform2<T>::V& point)
    {
        return transform.TransformPoint(point);
    }

    template <std::floating_point T>
    auto TransformDirection(const TTransform2<T>& transform, const typename TTransform2<T>::V& direction)
    {
        return transform.TransformDirection(direction);
    }

    template <std::floating_point T>
    auto InverseTransformPoint(const TTransform2<T>& transform, const typename TTransform2<T>::V& point)
    {
        return transform.InverseTransformPoint(point);
    }

    template <std::floating_point T>
    auto InverseTransformDirection(const TTransform2<T>& transform, const typename TTransform2<T>::V& direction)
    {
        return transform.InverseTransformDirection(direction);
    }

    template <std::floating_point T>
    auto ToMatrix(const TTransform2<T>& transform)
    {
        return transform.ToMatrix();
    }

    template <std::floating_point T>
    bool TryFromMatrix(const TMatrix3<T>& m, TTransform2<T>& result, std::type_identity_t<T> tolerance = Tolerance<T>)
    {
        return TTransform2<T>::TryFromMatrix(m, result, tolerance);
    }

    template <std::floating_point T>
    auto ToWorldSpace(const TTransform2<T>& parent, const TTransform2<T>& local)
    {
        return parent.ToWorldSpace(local);
    }

    template <std::floating_point T>
    auto ToLocalSpace(const TTransform2<T>& parent, const TTransform2<T>& world)
    {
        return parent.ToLocalSpace(world);
    }

    template <std::floating_point T>
    bool TryCompose(const TTransform2<T>& parent, const TTransform2<T>& local, TTransform2<T>& result,
                    std::type_identity_t<T> tolerance = Tolerance<T>)
    {
        return parent.TryCompose(local, result, tolerance);
    }

    template <std::floating_point T>
    bool TryInverse(const TTransform2<T>& transform, TTransform2<T>& result,
                    std::type_identity_t<T> tolerance = Tolerance<T>)
    {
        return transform.TryInverse(result, tolerance);
    }
} // namespace Loom::Math
