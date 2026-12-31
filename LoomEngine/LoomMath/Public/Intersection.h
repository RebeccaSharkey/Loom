// © 2025 Ctrl Alt Delete Games. All rights reserved.

#pragma once

#include "Geometry.h"

namespace Loom::Math
{
    namespace Detail
    {
        template <std::floating_point T, size_t N>
        bool SetRayHit(const TRay<T, N>& ray, T distance, TVector<T, N> normal, TRayHit<T, N>& hit, T maximum)
        {
            const auto point = ray.PointAt(distance);
            if (!(distance >= 0 && distance <= maximum) || !IsFinite(distance) || !point.IsFinite() ||
                !normal.IsFinite())
            {
                return false;
            }
            hit = {point, normal, distance};
            return true;
        }

        template <std::floating_point T, size_t N>
        bool RadialRoots(const TVector<T, N>& offset, const TVector<T, N>& direction, T radius, std::array<T, 2>& roots)
        {
            const T speed = direction.Length();
            if (!(speed > 0) || !IsFinite(speed))
            {
                return false;
            }
            const auto unit = direction / speed;
            // Measure perpendicular separation directly. Squaring the distance
            // along the ray would erase a small radius at large distances.
            T separation;
            if constexpr (N == 2)
            {
                separation = Abs(offset.Cross(unit));
            }
            else
            {
                separation = offset.Cross(unit).Length();
            }
            if (!(separation <= radius))
            {
                // A non-axis-aligned tangent can round one representable value
                // above its radius during projection. Keep this local to the
                // cylinder/sphere radius, never the distance along the ray.
                size_t nonzeroComponents = 0;
                for (size_t i = 0; i < N; ++i)
                {
                    nonzeroComponents += direction[i] != 0;
                }
                if (nonzeroComponents <= 1 || radius == 0 || !IsFinite(separation) ||
                    !(separation <= std::nextafter(radius, std::numeric_limits<T>::infinity())))
                {
                    return false;
                }
                separation = radius;
            }
            const T centre = -offset.Dot(unit);
            const T halfChord =
                radius == 0 ? T(0) : radius * Sqrt((radius - separation) / radius) * Sqrt(1 + separation / radius);
            T entry = centre - halfChord;
            T exit = centre + halfChord;
            // Recover the root near zero without subtracting nearly equal values.
            const T length = offset.Length();
            const auto recoverNearRoot = [&](T otherRoot)
            {
                const T difference = (length - radius) / otherRoot;
                return difference * length + difference * radius;
            };
            if (centre > 0 && exit != 0 && Abs(entry) < Abs(exit) / 2)
            {
                entry = recoverNearRoot(exit);
            }
            else if (centre < 0 && entry != 0 && Abs(exit) < Abs(entry) / 2)
            {
                exit = recoverNearRoot(entry);
            }
            roots = {entry / speed, exit / speed};
            return true;
        }

        template <std::floating_point T>
        bool TryCrossingParameters(const TVector2<T>& directionA, const TVector2<T>& directionB,
                                   const TVector2<T>& offset, T& parameterA, T& parameterB)
        {
            const T cross = directionA.Cross(directionB);
            if (cross == 0 || !IsFinite(cross))
            {
                return false;
            }
            const T a = offset.Cross(directionB) / cross;
            const T b = offset.Cross(directionA) / cross;
            if (!(a >= 0 && a <= 1 && b >= 0 && b <= 1))
            {
                return false;
            }
            parameterA = a;
            parameterB = b;
            return true;
        }
    } // namespace Detail

    template <std::floating_point T, size_t N>
    bool Raycast(const TRay<T, N>& ray, const TBounds<T, N>& bounds, TRayHit<T, N>& hit,
                 std::type_identity_t<T> maximum = std::numeric_limits<T>::infinity())
    {
        using V = TVector<T, N>;
        if (!ray.IsValid() || !bounds.IsValid() || !(maximum >= 0))
        {
            return false;
        }
        if (bounds.Contains(ray.Origin))
        {
            for (size_t i = 0; i < N; ++i)
            {
                if (ray.Origin[i] == bounds.Min[i] || ray.Origin[i] == bounds.Max[i])
                {
                    return Detail::SetRayHit(ray, T(0), ray.Origin[i] == bounds.Min[i] ? -V::Axis(i) : V::Axis(i), hit,
                                             maximum);
                }
            }
        }
        T near = -std::numeric_limits<T>::infinity(), far = std::numeric_limits<T>::infinity();
        V nearNormal{}, farNormal{};
        for (size_t i = 0; i < N; ++i)
        {
            if (ray.Direction[i] == 0)
            {
                if (ray.Origin[i] < bounds.Min[i] || ray.Origin[i] > bounds.Max[i])
                {
                    return false;
                }
                continue;
            }
            const T a = (bounds.Min[i] - ray.Origin[i]) / ray.Direction[i];
            const T b = (bounds.Max[i] - ray.Origin[i]) / ray.Direction[i];
            if (Min(a, b) > near)
            {
                near = Min(a, b);
                nearNormal = a <= b ? -V::Axis(i) : V::Axis(i);
            }
            if (Max(a, b) < far)
            {
                far = Max(a, b);
                farNormal = a <= b ? V::Axis(i) : -V::Axis(i);
            }
            if (near > far)
            {
                return false;
            }
        }
        return near >= 0 ? Detail::SetRayHit(ray, near, nearNormal, hit, maximum)
                         : Detail::SetRayHit(ray, far, farNormal, hit, maximum);
    }

    template <std::floating_point T, size_t N>
    bool Raycast(const TRay<T, N>& ray, const TBall<T, N>& ball, TRayHit<T, N>& hit,
                 std::type_identity_t<T> maximum = std::numeric_limits<T>::infinity())
    {
        if (!ray.IsValid() || !ball.IsValid())
        {
            return false;
        }
        using W = Detail::QueryReal<T>;
        using WideVector = TVector<W, N>;
        const WideVector offset = WideVector(ray.Origin) - WideVector(ball.Centre);
        const WideVector direction(ray.Direction);
        const W radius = ball.Radius;
        const W radiusSquared = radius * radius;
        // A boundary origin is already a surface hit, including oblique tangents.
        if ((radiusSquared > 0 && IsFinite(radiusSquared) && offset.LengthSquared() == radiusSquared) ||
            offset.Length() == radius)
        {
            return Detail::SetRayHit(ray, T(0), TVector<T, N>(offset.Normalized()), hit, maximum);
        }
        std::array<W, 2> roots;
        if (!Detail::RadialRoots(offset, direction, W(ball.Radius), roots))
        {
            return false;
        }
        const W distance = roots[0] >= 0 ? roots[0] : roots[1];
        if (!(distance >= 0 && distance <= W(maximum)) || !IsFinite(distance))
        {
            return false;
        }
        return Detail::SetRayHit(ray, Detail::ComponentCast<T>(distance),
                                 TVector<T, N>((offset + direction * distance).Normalized()), hit, maximum);
    }

    template <std::floating_point T, size_t N>
    bool Raycast(const TRay<T, N>& ray, const TCapsule<T, N>& capsule, TRayHit<T, N>& hit,
                 std::type_identity_t<T> maximum = std::numeric_limits<T>::infinity())
    {
        using W = Detail::QueryReal<T>;
        using V = TVector<W, N>;
        if (!ray.IsValid() || !capsule.IsValid() || !(maximum >= 0))
        {
            return false;
        }
        const V axisDelta = V(capsule.End) - V(capsule.Start);
        const W length = axisDelta.Length();
        if (length == 0)
        {
            return Raycast(ray, TBall<T, N>(capsule.Start, capsule.Radius), hit, maximum);
        }
        if (!IsFinite(length))
        {
            return false;
        }
        const V axis = axisDelta / length;
        const V offset = V(ray.Origin) - V(capsule.Start), rayDirection(ray.Direction);
        const W radius = capsule.Radius;
        const V startNormal = offset - axis * Clamp(offset.Dot(axis), W(0), length);
        if (startNormal.Length() == radius)
        {
            return Detail::SetRayHit(ray, T(0), TVector<T, N>(startNormal.Normalized()), hit, maximum);
        }
        W best = maximum;
        TRayHit<T, N> result;
        bool bHit = false;
        const auto consider = [&](W distance, V normal)
        {
            if (distance >= 0 && distance <= best && IsFinite(distance) &&
                Detail::SetRayHit(ray, Detail::ComponentCast<T>(distance), TVector<T, N>(normal.Normalized()), result,
                                  maximum))
            {
                best = distance;
                bHit = true;
            }
        };
        std::array<W, 2> roots;
        // Cross products give the distance from the infinite axis without
        // subtracting a potentially large axial projection.
        bool bSideRoots;
        if constexpr (N == 2)
        {
            bSideRoots = Detail::RadialRoots(TVector2<W>(axis.Cross(offset), 0),
                                             TVector2<W>(axis.Cross(rayDirection), 0), radius, roots);
        }
        else
        {
            bSideRoots = Detail::RadialRoots(axis.Cross(offset), axis.Cross(rayDirection), radius, roots);
        }
        if (bSideRoots)
        {
            for (W distance : roots)
            {
                const V point = offset + rayDirection * distance;
                const W axial = point.Dot(axis);
                if (axial >= 0 && axial <= length)
                {
                    consider(distance, point - axis * axial);
                }
            }
        }
        for (size_t i = 0; i < 2; ++i)
        {
            const V capOffset = V(ray.Origin) - V(i == 0 ? capsule.Start : capsule.End);
            if (Detail::RadialRoots(capOffset, rayDirection, radius, roots))
            {
                for (W distance : roots)
                {
                    const V normal = capOffset + rayDirection * distance;
                    if (i == 0 ? normal.Dot(axis) <= 0 : normal.Dot(axis) >= 0)
                    {
                        consider(distance, normal);
                    }
                }
            }
        }
        if (bHit)
        {
            hit = result;
        }
        return bHit;
    }

    template <std::floating_point T>
    bool Raycast(const TRay3<T>& ray, const TPlane<T>& plane, TRayHit3<T>& hit,
                 std::type_identity_t<T> maximum = std::numeric_limits<T>::infinity())
    {
        if (!ray.IsValid() || !plane.IsValid())
        {
            return false;
        }
        const T denominator = plane.Normal.Dot(ray.Direction);
        if (denominator == 0)
        {
            return false;
        }
        return Detail::SetRayHit(ray, -plane.SignedDistance(ray.Origin) / denominator, plane.Normal, hit, maximum);
    }

    template <std::floating_point T>
    bool Raycast(const TRay2<T>& ray, const TSegment2<T>& segment, TRayHit2<T>& hit,
                 std::type_identity_t<T> maximum = std::numeric_limits<T>::infinity())
    {
        if (!ray.IsValid() || !segment.IsValid())
        {
            return false;
        }
        const auto edge = segment.End - segment.Start;
        const auto delta = segment.Start - ray.Origin;
        const T denominator = ray.Direction.Cross(edge);
        if (denominator == 0)
        {
            if (delta.Cross(ray.Direction) != 0)
            {
                return false;
            }
            const T a = delta.Dot(ray.Direction), b = (segment.End - ray.Origin).Dot(ray.Direction);
            const T t = Max(T(0), Min(a, b));
            return t <= Max(a, b) && Detail::SetRayHit(ray, t, edge.Perpendicular().Normalized(), hit, maximum);
        }
        const T u = delta.Cross(ray.Direction) / denominator;
        return u >= 0 && u <= 1 &&
               Detail::SetRayHit(ray, delta.Cross(edge) / denominator, edge.Perpendicular().Normalized(), hit, maximum);
    }

    template <std::floating_point T>
    bool Raycast(const TRay2<T>& ray, const TTriangle2<T>& triangle, TRayHit2<T>& hit,
                 std::type_identity_t<T> maximum = std::numeric_limits<T>::infinity())
    {
        if (!triangle.IsValid())
        {
            return false;
        }
        const std::array<TSegment2<T>, 3> edges{
            {{triangle.A, triangle.B}, {triangle.B, triangle.C}, {triangle.C, triangle.A}}};
        bool bHit = false;
        TRayHit2<T> result;
        const bool bCounterClockwise = (triangle.B - triangle.A).Cross(triangle.C - triangle.A) > 0;
        for (const auto& edge : edges)
        {
            if (Raycast(ray, edge, result, maximum))
            {
                maximum = result.Distance;
                result.Normal = bCounterClockwise ? -result.Normal : result.Normal;
                hit = result;
                bHit = true;
            }
        }
        return bHit;
    }

    template <std::floating_point T>
    bool Raycast(const TRay3<T>& ray, const TTriangle3<T>& triangle, TRayHit3<T>& hit,
                 std::type_identity_t<T> maximum = std::numeric_limits<T>::infinity())
    {
        if (!triangle.IsValid())
        {
            return false;
        }
        TRayHit3<T> result;
        TVector3<T> weights;
        if (!Raycast(ray, TPlane<T>::FromPointNormal(triangle.A, triangle.Normal()), result, maximum) ||
            !triangle.TryBarycentric(result.Position, weights) || weights.X < -Tolerance<T> ||
            weights.Y < -Tolerance<T> || weights.Z < -Tolerance<T>)
        {
            return false;
        }
        hit = result;
        return true;
    }

    template <std::floating_point T, size_t N>
    bool Raycast(const TRay<T, N>& ray, const TOrientedBox<T, N>& box, TRayHit<T, N>& hit,
                 std::type_identity_t<T> maximum = std::numeric_limits<T>::infinity())
    {
        if (!ray.IsValid() || !box.IsValid())
        {
            return false;
        }
        const TRay<T, N> local(box.LocalPoint(ray.Origin), box.InverseRotateDirection(ray.Direction));
        TRayHit<T, N> result;
        if (!Raycast(local, TBounds<T, N>(-box.HalfExtents, box.HalfExtents), result, maximum))
        {
            return false;
        }
        return Detail::SetRayHit(ray, result.Distance, box.RotateDirection(result.Normal), hit, maximum);
    }

    template <std::floating_point T, size_t N>
    bool Intersects(const TBounds<T, N>& bounds, const TBall<T, N>& ball)
    {
        return ball.Intersects(bounds);
    }

    template <std::floating_point T, size_t N>
    T DistanceSquared(const TSegment<T, N>& a, const TSegment<T, N>& b)
    {
        using W = Detail::QueryReal<T>;
        using V = TVector<W, N>;
        const V directionA = V(a.End) - V(a.Start), directionB = V(b.End) - V(b.Start);
        const V offset = V(b.Start) - V(a.Start);

        // A cross product avoids the cancellation in |a|²|b|² - (a dot b)².
        // Check the unconstrained minimum before considering the four endpoints.
        if constexpr (N == 2)
        {
            W parameterA, parameterB;
            if (Detail::TryCrossingParameters(directionA, directionB, offset, parameterA, parameterB))
            {
                return 0;
            }
        }
        else
        {
            const V cross = directionA.Cross(directionB);
            const W length = cross.Length();
            if (length > 0 && IsFinite(length))
            {
                const V normal = cross / length;
                const W parameterA = offset.Cross(directionB).Dot(normal) / length;
                const W parameterB = offset.Cross(directionA).Dot(normal) / length;
                if (parameterA >= 0 && parameterA <= 1 && parameterB >= 0 && parameterB <= 1)
                {
                    const W distance = offset.Dot(normal);
                    return Detail::ComponentCast<T>(distance * distance);
                }
            }
        }

        const TSegment<W, N> wideA(a), wideB(b);
        return Detail::ComponentCast<T>(Min(Min(wideA.DistanceSquared(wideB.Start), wideA.DistanceSquared(wideB.End)),
                                            Min(wideB.DistanceSquared(wideA.Start), wideB.DistanceSquared(wideA.End))));
    }

    template <std::floating_point T, size_t N>
    T Distance(const TSegment<T, N>& a, const TSegment<T, N>& b)
    {
        return Sqrt(DistanceSquared(a, b));
    }

    template <std::floating_point T, size_t N>
    bool Intersects(const TCapsule<T, N>& a, const TCapsule<T, N>& b)
    {
        const T radius = a.Radius + b.Radius;
        return a.IsValid() && b.IsValid() && DistanceSquared(a.Axis(), b.Axis()) <= radius * radius;
    }

    template <std::floating_point T>
    bool TryIntersection(const TSegment2<T>& a, const TSegment2<T>& b, TVector2<T>& point)
    {
        using W = Detail::QueryReal<T>;
        using V = TVector2<W>;
        if (!a.IsValid() || !b.IsValid())
        {
            return false;
        }
        W parameterA, parameterB;
        if (!Detail::TryCrossingParameters(V(a.End) - V(a.Start), V(b.End) - V(b.Start), V(b.Start) - V(a.Start),
                                           parameterA, parameterB))
        {
            return false;
        }
        const TVector2<T> crossing(V::Lerp(V(a.Start), V(a.End), parameterA));
        if (!crossing.IsFinite())
        {
            return false;
        }
        point = crossing;
        return true;
    }

    template <std::floating_point T>
    bool Intersects(const TSegment2<T>& a, const TSegment2<T>& b)
    {
        if (!a.IsValid() || !b.IsValid() || !a.GetBounds().Intersects(b.GetBounds()))
        {
            return false;
        }
        using W = Detail::QueryReal<T>;
        using V = TVector2<W>;
        const V directionA = V(a.End) - V(a.Start), directionB = V(b.End) - V(b.Start);
        const W a1 = directionA.Cross(V(b.Start) - V(a.Start)), a2 = directionA.Cross(V(b.End) - V(a.Start));
        const W b1 = directionB.Cross(V(a.Start) - V(b.Start)), b2 = directionB.Cross(V(a.End) - V(b.Start));
        return Sign(a1) * Sign(a2) <= 0 && Sign(b1) * Sign(b2) <= 0;
    }

    template <std::floating_point T, size_t N>
    bool Intersects(const TOrientedBox<T, N>& a, const TOrientedBox<T, N>& b)
    {
        using V = TVector<T, N>;
        if (!a.IsValid() || !b.IsValid())
        {
            return false;
        }
        std::array<V, N> axesA, axesB;
        for (size_t i = 0; i < N; ++i)
        {
            axesA[i] = a.RotateDirection(V::Axis(i));
            axesB[i] = b.RotateDirection(V::Axis(i));
        }
        const auto delta = b.Centre - a.Centre;
        const auto separated = [&](V axis)
        {
            if (!axis.TryNormalize(axis))
            {
                return false;
            }
            T rA = 0, rB = 0;
            for (size_t i = 0; i < N; ++i)
            {
                rA += a.HalfExtents[i] * Abs(axis.Dot(axesA[i]));
                rB += b.HalfExtents[i] * Abs(axis.Dot(axesB[i]));
            }
            return Abs(delta.Dot(axis)) > rA + rB;
        };
        for (size_t i = 0; i < N; ++i)
        {
            if (separated(axesA[i]) || separated(axesB[i]))
            {
                return false;
            }
        }
        if constexpr (N == 3)
        {
            for (const auto& axisA : axesA)
            {
                for (const auto& axisB : axesB)
                {
                    if (separated(axisA.Cross(axisB)))
                    {
                        return false;
                    }
                }
            }
        }
        return true;
    }

    template <std::floating_point T, size_t N>
    bool Intersects(const TOrientedBox<T, N>& a, const TBounds<T, N>& b)
    {
        return b.IsValid() && Intersects(a, TOrientedBox<T, N>(b.Centre(), b.HalfExtents()));
    }

    template <std::floating_point T, size_t N>
    auto Barycentric(const TTriangle<T, N>& triangle, TVector<T, N> point)
    {
        return triangle.Barycentric(point);
    }

    template <std::floating_point T, size_t N>
    bool TryBarycentric(const TTriangle<T, N>& triangle, TVector<T, N> point, TVector3<T>& weights)
    {
        return triangle.TryBarycentric(point, weights);
    }

    template <std::floating_point T>
    constexpr T SignedDistance(const TPlane<T>& plane, TVector3<T> point)
    {
        return plane.SignedDistance(point);
    }

    template <std::floating_point T, size_t N>
    bool Intersects(const TBounds<T, N>& bounds, const TOrientedBox<T, N>& box)
    {
        return Intersects(box, bounds);
    }

    template <std::floating_point T, size_t N>
    bool Intersects(const TBall<T, N>& ball, const TCapsule<T, N>& capsule)
    {
        return capsule.Intersects(ball);
    }

    template <std::floating_point T>
    bool Intersects(const TPlane<T>& plane, const TSegment3<T>& segment)
    {
        if (!plane.IsValid() || !segment.IsValid())
        {
            return false;
        }
        const T a = plane.SignedDistance(segment.Start), b = plane.SignedDistance(segment.End);
        return IsFinite(a) && IsFinite(b) && Sign(a) * Sign(b) <= 0;
    }

    template <std::floating_point T>
    bool Intersects(const TSegment3<T>& segment, const TPlane<T>& plane)
    {
        return Intersects(plane, segment);
    }

    template <std::floating_point T>
    bool Intersects(const TSphere<T>& sphere, const TPlane<T>& plane)
    {
        return plane.Intersects(sphere);
    }

    template <std::floating_point T>
    bool Intersects(const TBounds3<T>& bounds, const TPlane<T>& plane)
    {
        return plane.Intersects(bounds);
    }

    template <typename Shape, typename Point>
        requires requires(const Shape& shape, const Point& point) { shape.Contains(point); }
    constexpr bool Contains(const Shape& shape, const Point& point)
    {
        return shape.Contains(point);
    }

    template <typename A, typename B>
        requires requires(const A& a, const B& b) { a.Intersects(b); }
    constexpr bool Intersects(const A& a, const B& b)
    {
        return a.Intersects(b);
    }

    template <typename A, typename B>
        requires requires(const A& a, const B& b) { a.Overlaps(b); }
    constexpr bool Overlaps(const A& a, const B& b)
    {
        return a.Overlaps(b);
    }

    template <typename Shape, typename Point>
        requires requires(const Shape& shape, const Point& point) { shape.ClosestPoint(point); }
    constexpr auto ClosestPoint(const Shape& shape, const Point& point)
    {
        return shape.ClosestPoint(point);
    }

    template <typename Shape, typename Point>
        requires requires(const Shape& shape, const Point& point) { shape.Distance(point); }
    constexpr auto Distance(const Shape& shape, const Point& point)
    {
        return shape.Distance(point);
    }

    template <typename Shape, typename Point>
        requires requires(const Shape& shape, const Point& point) {
            shape.ClosestPoint(point);
            shape.DistanceSquared(point);
        }
    constexpr auto DistanceSquared(const Shape& shape, const Point& point)
    {
        return shape.DistanceSquared(point);
    }

    template <typename Shape>
        requires requires(const Shape& shape) { shape.GetBounds(); }
    constexpr auto GetBounds(const Shape& shape)
    {
        return shape.GetBounds();
    }

    template <typename Shape>
        requires requires(const Shape& shape) { shape.IsValid(); }
    constexpr bool IsValid(const Shape& shape)
    {
        return shape.IsValid();
    }

    template <typename Shape>
        requires requires(const Shape& shape) { shape.Centre(); }
    constexpr auto Centre(const Shape& shape)
    {
        return shape.Centre();
    }

    template <typename Shape>
        requires requires(const Shape& shape) { shape.Area(); }
    constexpr auto Area(const Shape& shape)
    {
        return shape.Area();
    }

    template <typename Shape>
        requires requires(const Shape& shape) { shape.Volume(); }
    constexpr auto Volume(const Shape& shape)
    {
        return shape.Volume();
    }

    template <typename Shape, typename Amount>
        requires requires(const Shape& shape, Amount amount) { shape.Expanded(amount); }
    constexpr auto Expanded(const Shape& shape, Amount amount)
    {
        return shape.Expanded(amount);
    }

    template <std::floating_point T, size_t N>
    constexpr auto Union(const TBounds<T, N>& a, const TBounds<T, N>& b)
    {
        return a.Union(b);
    }

    template <std::floating_point T, size_t N>
    constexpr bool TryIntersection(const TBounds<T, N>& a, const TBounds<T, N>& b, TBounds<T, N>& result)
    {
        return a.TryIntersection(b, result);
    }
} // namespace Loom::Math
