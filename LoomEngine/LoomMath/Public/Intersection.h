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

        template <std::floating_point T>
        bool QuadraticRoots(T a, T b, T c, std::array<T, 2>& roots)
        {
            // Solve a*t*t + 2*b*t + c = 0.
            const T discriminant = b * b - a * c;
            if (!(a > 0 && discriminant >= 0) || !IsFinite(discriminant))
            {
                return false;
            }
            const T q = -b - std::copysign(Sqrt(discriminant), b);
            const T x = q / a, y = q == 0 ? -b / a : c / q;
            roots = {Min(x, y), Max(x, y)};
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
        const auto delta = ray.Origin - ball.Centre;
        std::array<T, 2> roots;
        if (!Detail::QuadraticRoots(ray.Direction.LengthSquared(), delta.Dot(ray.Direction),
                                    delta.LengthSquared() - ball.Radius * ball.Radius, roots))
        {
            return false;
        }
        const T distance = roots[0] >= 0 ? roots[0] : roots[1];
        return Detail::SetRayHit(ray, distance, (ray.PointAt(distance) - ball.Centre).Normalized(), hit, maximum);
    }

    template <std::floating_point T, size_t N>
    bool Raycast(const TRay<T, N>& ray, const TCapsule<T, N>& capsule, TRayHit<T, N>& hit,
                 std::type_identity_t<T> maximum = std::numeric_limits<T>::infinity())
    {
        using V = TVector<T, N>;
        if (!ray.IsValid() || !capsule.IsValid() || !(maximum >= 0))
        {
            return false;
        }
        const T length = capsule.Axis().Length();
        if (length == 0)
        {
            return Raycast(ray, TBall<T, N>(capsule.Start, capsule.Radius), hit, maximum);
        }
        const V startNormal = ray.Origin - capsule.Axis().ClosestPoint(ray.Origin);
        if (startNormal.Length() == capsule.Radius)
        {
            return Detail::SetRayHit(ray, T(0), startNormal.Normalized(), hit, maximum);
        }
        const V axis = capsule.Axis().Direction(), delta = ray.Origin - capsule.Start;
        const V direction = ray.Direction - axis * ray.Direction.Dot(axis);
        const V origin = delta - axis * delta.Dot(axis);
        const T radiusSquared = capsule.Radius * capsule.Radius;
        T best = maximum;
        TRayHit<T, N> result;
        bool bHit = false;
        const auto consider = [&](T t, V normal)
        {
            if (Detail::SetRayHit(ray, t, normal.Normalized(), result, best))
            {
                best = t;
                bHit = true;
            }
        };
        std::array<T, 2> roots;
        if (Detail::QuadraticRoots(direction.LengthSquared(), origin.Dot(direction),
                                   origin.LengthSquared() - radiusSquared, roots))
        {
            for (T t : roots)
            {
                const V point = ray.PointAt(t) - capsule.Start;
                const T axial = point.Dot(axis);
                if (axial >= 0 && axial <= length)
                {
                    consider(t, point - axis * axial);
                }
            }
        }
        for (size_t i = 0; i < 2; ++i)
        {
            const V centre = i == 0 ? capsule.Start : capsule.End;
            const V offset = ray.Origin - centre;
            if (Detail::QuadraticRoots(ray.Direction.LengthSquared(), offset.Dot(ray.Direction),
                                       offset.LengthSquared() - radiusSquared, roots))
            {
                for (T t : roots)
                {
                    const V normal = ray.PointAt(t) - centre;
                    if (i == 0 ? normal.Dot(axis) <= 0 : normal.Dot(axis) >= 0)
                    {
                        consider(t, normal);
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
        const auto d1 = a.End - a.Start, d2 = b.End - b.Start, r = a.Start - b.Start;
        const T aa = d1.Dot(d1), ee = d2.Dot(d2), ff = d2.Dot(r);
        T s = 0, t = 0;
        if (aa == 0 && ee == 0)
        {
            return r.LengthSquared();
        }
        if (aa == 0)
        {
            t = Saturate(ff / ee);
        }
        else
        {
            const T cc = d1.Dot(r);
            if (ee == 0)
            {
                s = Saturate(-cc / aa);
            }
            else
            {
                const T bb = d1.Dot(d2), denominator = aa * ee - bb * bb;
                s = denominator > 0 ? Saturate((bb * ff - cc * ee) / denominator) : T(0);
                t = (bb * s + ff) / ee;
                if (t < 0)
                {
                    t = 0;
                    s = Saturate(-cc / aa);
                }
                else if (t > 1)
                {
                    t = 1;
                    s = Saturate((bb - cc) / aa);
                }
            }
        }
        return a.PointAt(s).DistanceSquared(b.PointAt(t));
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
        const auto u = a.End - a.Start, v = b.End - b.Start, delta = b.Start - a.Start;
        const T denominator = u.Cross(v);
        if (denominator == 0 || !a.IsValid() || !b.IsValid())
        {
            return false;
        }
        const T s = delta.Cross(v) / denominator, t = delta.Cross(u) / denominator;
        if (!(s >= 0 && s <= 1 && t >= 0 && t <= 1))
        {
            return false;
        }
        point = a.PointAt(s);
        return true;
    }

    template <std::floating_point T>
    bool Intersects(const TSegment2<T>& a, const TSegment2<T>& b)
    {
        if (!a.IsValid() || !b.IsValid() || !a.GetBounds().Intersects(b.GetBounds()))
        {
            return false;
        }
        const auto u = a.End - a.Start, v = b.End - b.Start;
        const T a1 = u.Cross(b.Start - a.Start), a2 = u.Cross(b.End - a.Start);
        const T b1 = v.Cross(a.Start - b.Start), b2 = v.Cross(a.End - b.Start);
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
