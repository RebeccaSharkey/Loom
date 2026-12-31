// © 2025 Ctrl Alt Delete Games. All rights reserved.

#pragma once

#include "Quaternion.h"

namespace Loom
{
    template <std::floating_point T>
    struct TTransform
    {
        using V = TVector3<T>;
        using Q = TQuaternion<T>;
        using M = TMatrix4<T>;

        V Position{};
        Q Rotation{};
        V Scale = V::One();

        constexpr TTransform() = default;
        constexpr TTransform(const V& position, const Q& rotation, const V& scale = V::One())
            : Position(position), Rotation(rotation), Scale(scale)
        {
        }
        template <typename U>
        constexpr explicit TTransform(const TTransform<U>& other)
            : Position(other.Position), Rotation(other.Rotation), Scale(other.Scale)
        {
        }

        static constexpr TTransform Identity() { return {}; }
        constexpr bool operator==(const TTransform&) const = default;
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

        static bool TryFromMatrix(const M& m, TTransform& result, T tolerance = Math::Tolerance<T>)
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
            result = TTransform(V(m[3]), rotation, scale);
            return true;
        }

        // Matrix results preserve shear. Checked TRS operations reject it.
        M ToWorldSpace(const TTransform& local) const { return ToMatrix() * local.ToMatrix(); }
        M ToLocalSpace(const TTransform& world) const { return ToMatrix().Inverse() * world.ToMatrix(); }

        bool TryCompose(const TTransform& local, TTransform& result, T tolerance = Math::Tolerance<T>) const
        {
            Q unit;
            if (!Rotation.TryNormalize(unit) || !local.Rotation.TryNormalize(unit))
            {
                return false;
            }
            return TryFromMatrix(ToWorldSpace(local), result, tolerance);
        }
        bool TryInverse(TTransform& result, T tolerance = Math::Tolerance<T>) const
        {
            Q unit;
            M inverse;
            return Rotation.TryNormalize(unit) && ToMatrix().TryInverse(inverse, tolerance) &&
                   TryFromMatrix(inverse, result, tolerance);
        }
    };

    using TransformF = TTransform<float32>;
    using TransformD = TTransform<float64>;
    using Transform = TransformF;
} // namespace Loom

namespace Loom::Math
{
    template <std::floating_point T>
    constexpr bool IsFinite(const TTransform<T>& transform)
    {
        return transform.IsFinite();
    }

    template <std::floating_point T>
    auto TransformPoint(const TTransform<T>& transform, const typename TTransform<T>::V& point)
    {
        return transform.TransformPoint(point);
    }

    template <std::floating_point T>
    auto TransformDirection(const TTransform<T>& transform, const typename TTransform<T>::V& direction)
    {
        return transform.TransformDirection(direction);
    }

    template <std::floating_point T>
    auto InverseTransformPoint(const TTransform<T>& transform, const typename TTransform<T>::V& point)
    {
        return transform.InverseTransformPoint(point);
    }

    template <std::floating_point T>
    auto InverseTransformDirection(const TTransform<T>& transform, const typename TTransform<T>::V& direction)
    {
        return transform.InverseTransformDirection(direction);
    }

    template <std::floating_point T>
    auto ToMatrix(const TTransform<T>& transform)
    {
        return transform.ToMatrix();
    }

    template <std::floating_point T>
    bool TryFromMatrix(const TMatrix4<T>& m, TTransform<T>& result, std::type_identity_t<T> tolerance = Tolerance<T>)
    {
        return TTransform<T>::TryFromMatrix(m, result, tolerance);
    }

    template <std::floating_point T>
    auto ToWorldSpace(const TTransform<T>& parent, const TTransform<T>& local)
    {
        return parent.ToWorldSpace(local);
    }

    template <std::floating_point T>
    auto ToLocalSpace(const TTransform<T>& parent, const TTransform<T>& world)
    {
        return parent.ToLocalSpace(world);
    }

    template <std::floating_point T>
    bool TryCompose(const TTransform<T>& parent, const TTransform<T>& local, TTransform<T>& result,
                    std::type_identity_t<T> tolerance = Tolerance<T>)
    {
        return parent.TryCompose(local, result, tolerance);
    }

    template <std::floating_point T>
    bool TryInverse(const TTransform<T>& transform, TTransform<T>& result,
                    std::type_identity_t<T> tolerance = Tolerance<T>)
    {
        return transform.TryInverse(result, tolerance);
    }
} // namespace Loom::Math
