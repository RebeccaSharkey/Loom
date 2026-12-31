// © 2025 Ctrl Alt Delete Games. All rights reserved.

#pragma once

#include "Intersection.h"

namespace Loom
{
    enum class FrustumClassification
    {
        Outside,
        Intersecting,
        Inside
    };

    template <std::floating_point T>
    struct TFrustum
    {
        using V = TVector3<T>;
        // Left, right, bottom, top, near, far. Normals point inwards.
        std::array<TPlane<T>, 6> Planes{};

        constexpr TFrustum()
        {
            for (auto& plane : Planes)
            {
                plane.Normal = {};
            }
        }

        static TFrustum FromMatrix(const TMatrix4<T>& viewProjection, ClipDepth depth)
        {
            TFrustum result;
            if (!TryFromMatrix(viewProjection, depth, result))
            {
                throw std::domain_error("Invalid frustum");
            }
            return result;
        }
        static bool TryFromMatrix(const TMatrix4<T>& viewProjection, ClipDepth depth, TFrustum& result)
        {
            if (!viewProjection.IsFinite())
            {
                return false;
            }
            const auto row = [&](size_t index)
            {
                return TVector4<T>(viewProjection(index, 0), viewProjection(index, 1), viewProjection(index, 2),
                                   viewProjection(index, 3));
            };
            const auto r0 = row(0), r1 = row(1), r2 = row(2), r3 = row(3);
            const std::array<TVector4<T>, 6> equations{
                r3 + r0, r3 - r0, r3 + r1, r3 - r1, depth == ClipDepth::ZeroToOne ? r2 : r3 + r2, r3 - r2};
            TFrustum frustum;
            for (size_t i = 0; i < equations.size(); ++i)
            {
                if (!TPlane<T>::TryFromNormalOffset(V(equations[i]), -equations[i].W, frustum.Planes[i]))
                {
                    return false;
                }
            }
            result = frustum;
            return true;
        }
        bool IsValid() const
        {
            for (const auto& plane : Planes)
            {
                if (!plane.IsValid())
                {
                    return false;
                }
            }
            return true;
        }
        template <typename Radius>
        FrustumClassification ClassifyExtent(V centre, Radius radius) const
        {
            if (!centre.IsFinite() || !IsValid())
            {
                return FrustumClassification::Outside;
            }
            bool bIntersecting = false;
            for (const auto& plane : Planes)
            {
                const T d = plane.SignedDistance(centre), r = radius(plane.Normal);
                if (d < -r)
                {
                    return FrustumClassification::Outside;
                }
                if (d <= r)
                {
                    bIntersecting = true;
                }
            }
            return bIntersecting ? FrustumClassification::Intersecting : FrustumClassification::Inside;
        }
        FrustumClassification Classify(V point) const
        {
            return ClassifyExtent(point,
                                  [](V)
                                  {
                                      return T(0);
                                  });
        }
        FrustumClassification Classify(const TSphere<T>& sphere) const
        {
            if (!sphere.IsValid())
            {
                return FrustumClassification::Outside;
            }
            return ClassifyExtent(sphere.Centre,
                                  [&](V)
                                  {
                                      return sphere.Radius;
                                  });
        }
        FrustumClassification Classify(const TBounds3<T>& bounds) const
        {
            if (!bounds.IsValid())
            {
                return FrustumClassification::Outside;
            }
            return ClassifyExtent(bounds.Centre(),
                                  [&](V n)
                                  {
                                      return n.Abs().Dot(bounds.HalfExtents());
                                  });
        }
        FrustumClassification Classify(const TOrientedBox3<T>& box) const
        {
            if (!box.IsValid())
            {
                return FrustumClassification::Outside;
            }
            return ClassifyExtent(box.Centre,
                                  [&](V n)
                                  {
                                      return box.InverseRotateDirection(n).Abs().Dot(box.HalfExtents);
                                  });
        }
        template <typename Shape>
        bool Intersects(const Shape& shape) const
        {
            return Classify(shape) != FrustumClassification::Outside;
        }
        template <typename Shape>
        bool Contains(const Shape& shape) const
        {
            return Classify(shape) == FrustumClassification::Inside;
        }
    };

    using FrustumF = TFrustum<float32>;
    using FrustumD = TFrustum<float64>;
    using Frustum = FrustumF;
} // namespace Loom

namespace Loom::Math
{
    template <std::floating_point T, typename Shape>
    FrustumClassification Classify(const TFrustum<T>& frustum, const Shape& shape)
    {
        return frustum.Classify(shape);
    }

    template <std::floating_point T>
    bool TryProjectToScreen(const TVector3<T>& point, const TMatrix4<T>& viewProjection, const TRect<T>& viewport,
                            ClipDepth depth, TVector3<T>& result)
    {
        if (!point.IsFinite() || !viewProjection.IsFinite() || !viewport.IsValid() || viewport.IsEmpty())
        {
            return false;
        }
        const TVector4<T> clip = viewProjection * TVector4<T>(point, 1);
        if (!clip.IsFinite() || clip.W == 0)
        {
            return false;
        }
        const TVector3<T> ndc = TVector3<T>(clip) / clip.W;
        const TVector3<T> screen(viewport.Left() + (ndc.X + 1) * viewport.Size.X / 2,
                                 viewport.Top() + (1 - ndc.Y) * viewport.Size.Y / 2,
                                 depth == ClipDepth::ZeroToOne ? ndc.Z : (ndc.Z + 1) / 2);
        if (!screen.IsFinite())
        {
            return false;
        }
        result = screen;
        return true;
    }

    template <std::floating_point T>
    TVector3<T> ProjectToScreen(const TVector3<T>& point, const TMatrix4<T>& viewProjection, const TRect<T>& viewport,
                                ClipDepth depth)
    {
        TVector3<T> result;
        if (!TryProjectToScreen(point, viewProjection, viewport, depth, result))
        {
            throw std::domain_error("Cannot project point");
        }
        return result;
    }

    template <std::floating_point T>
    bool TryUnprojectWithInverse(const TVector3<T>& screen, const TMatrix4<T>& inverseViewProjection,
                                 const TRect<T>& viewport, ClipDepth depth, TVector3<T>& result)
    {
        if (!screen.IsFinite() || !inverseViewProjection.IsFinite() || !viewport.IsValid() || viewport.IsEmpty())
        {
            return false;
        }
        const TVector4<T> clip(2 * (screen.X - viewport.Left()) / viewport.Size.X - 1,
                               1 - 2 * (screen.Y - viewport.Top()) / viewport.Size.Y,
                               depth == ClipDepth::ZeroToOne ? screen.Z : 2 * screen.Z - 1, 1);
        const TVector4<T> world = inverseViewProjection * clip;
        if (!world.IsFinite() || world.W == 0)
        {
            return false;
        }
        const TVector3<T> point = TVector3<T>(world) / world.W;
        if (!point.IsFinite())
        {
            return false;
        }
        result = point;
        return true;
    }

    template <std::floating_point T>
    bool TryUnprojectFromScreen(const TVector3<T>& screen, const TMatrix4<T>& viewProjection, const TRect<T>& viewport,
                                ClipDepth depth, TVector3<T>& result)
    {
        TMatrix4<T> inverse;
        return viewProjection.TryInverse(inverse) && TryUnprojectWithInverse(screen, inverse, viewport, depth, result);
    }

    template <std::floating_point T>
    TVector3<T> UnprojectFromScreen(const TVector3<T>& screen, const TMatrix4<T>& viewProjection,
                                    const TRect<T>& viewport, ClipDepth depth)
    {
        TVector3<T> result;
        if (!TryUnprojectFromScreen(screen, viewProjection, viewport, depth, result))
        {
            throw std::domain_error("Cannot unproject point");
        }
        return result;
    }

    template <std::floating_point T>
    bool TryScreenPointToRay(const TVector2<T>& screen, const TMatrix4<T>& viewProjection, const TRect<T>& viewport,
                             ClipDepth depth, TRay3<T>& ray)
    {
        TMatrix4<T> inverse;
        TVector3<T> near, far;
        return viewProjection.TryInverse(inverse) &&
               TryUnprojectWithInverse(TVector3<T>(screen, 0), inverse, viewport, depth, near) &&
               TryUnprojectWithInverse(TVector3<T>(screen, 1), inverse, viewport, depth, far) &&
               TRay3<T>::TryFromDirection(near, far - near, ray);
    }

    template <std::floating_point T>
    TRay3<T> ScreenPointToRay(const TVector2<T>& screen, const TMatrix4<T>& viewProjection, const TRect<T>& viewport,
                              ClipDepth depth)
    {
        TRay3<T> result;
        if (!TryScreenPointToRay(screen, viewProjection, viewport, depth, result))
        {
            throw std::domain_error("Cannot construct screen ray");
        }
        return result;
    }

    template <std::floating_point T, size_t N>
    bool TryTransformNormal(const TMatrix<T, N>& matrix, const TVector<T, N>& normal, TVector<T, N>& result)
        requires(N == 2 || N == 3)
    {
        TMatrix<T, N> inverse;
        return matrix.TryInverse(inverse) && (inverse.Transposed() * normal).TryNormalize(result);
    }

    template <std::floating_point T, size_t N>
    bool TryTransformNormal(const TMatrix<T, N + 1>& matrix, const TVector<T, N>& normal, TVector<T, N>& result)
        requires(N == 2 || N == 3)
    {
        if (!matrix.IsFinite())
        {
            return false;
        }
        TMatrix<T, N> linear;
        for (size_t i = 0; i < N; ++i)
        {
            if (matrix(N, i) != 0)
            {
                return false;
            }
            linear[i] = TVector<T, N>(matrix[i]);
        }
        return matrix(N, N) == 1 && TryTransformNormal(linear, normal, result);
    }

    template <std::floating_point T, size_t N, size_t M>
    TVector<T, N> TransformNormal(const TMatrix<T, M>& matrix, const TVector<T, N>& normal)
        requires((N == 2 || N == 3) && (M == N || M == N + 1))
    {
        TVector<T, N> result;
        if (!TryTransformNormal(matrix, normal, result))
        {
            throw std::domain_error("Cannot transform normal");
        }
        return result;
    }

    template <std::floating_point T, size_t N>
    TBounds<T, N> TransformBounds(const TMatrix<T, N + 1>& matrix, const TBounds<T, N>& bounds)
    {
        if (!bounds.IsValid() || !matrix.IsFinite() || matrix(N, N) != 1)
        {
            throw std::domain_error("Invalid affine bounds transformation");
        }
        for (size_t i = 0; i < N; ++i)
        {
            if (matrix(N, i) != 0)
            {
                throw std::domain_error("Bounds require an affine transformation");
            }
        }
        using V = TVector<T, N>;
        // Select the extremal contribution of each input axis and retain the
        // same summation order as TransformPoint, including translation last.
        V minimum, maximum;
        for (size_t axis = 0; axis < N; ++axis)
        {
            const V a = V(matrix[axis]) * bounds.Min[axis], b = V(matrix[axis]) * bounds.Max[axis];
            minimum += V::Min(a, b);
            maximum += V::Max(a, b);
        }
        const V translation(matrix[N]);
        const TBounds<T, N> transformed(minimum + translation, maximum + translation);
        if (!transformed.IsValid())
        {
            throw std::domain_error("Non-finite transformed bounds");
        }
        return transformed;
    }
} // namespace Loom::Math
