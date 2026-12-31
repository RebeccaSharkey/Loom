// © 2025 Ctrl Alt Delete Games. All rights reserved.

#pragma once

#include "Transform.h"
#include "Rect.h"
#include <span>
#include <array>

namespace Loom
{
    namespace Math::Detail
    {
        template <std::floating_point T>
        using QueryReal = std::conditional_t<(sizeof(T) < sizeof(float64)), float64, T>;
    }

    template <std::floating_point T, size_t N>
    struct TBounds
    {
        using V = TVector<T, N>;
        V Min{}, Max{};
        constexpr TBounds() = default;
        constexpr TBounds(V min, V max) : Min(min), Max(max) {}
        template <typename U>
        constexpr explicit TBounds(const TBounds<U, N>& b) : Min(b.Min), Max(b.Max)
        {
        }
        constexpr bool operator==(const TBounds&) const = default;
        constexpr bool IsFinite() const { return Min.IsFinite() && Max.IsFinite(); }
        constexpr bool IsValid() const
        {
            if (!IsFinite())
            {
                return false;
            }
            for (size_t i = 0; i < N; ++i)
            {
                if (Min[i] > Max[i])
                {
                    return false;
                }
            }
            return true;
        }
        static constexpr TBounds FromPoints(V a, V b) { return {V::Min(a, b), V::Max(a, b)}; }
        static TBounds FromPoints(std::span<const V> points)
        {
            if (points.empty())
            {
                throw std::invalid_argument("Empty bounds point set");
            }
            TBounds bounds(points.front(), points.front());
            for (const auto& point : points)
            {
                if (!point.IsFinite())
                {
                    throw std::domain_error("Non-finite point");
                }
                bounds.Min = V::Min(bounds.Min, point);
                bounds.Max = V::Max(bounds.Max, point);
            }
            return bounds;
        }
        static constexpr TBounds FromCentre(V centre, V halfExtents)
        {
            return {centre - halfExtents, centre + halfExtents};
        }
        constexpr TBounds Normalized() const { return FromPoints(Min, Max); }
        constexpr V Centre() const { return V::Lerp(Min, Max, T(0.5)); }
        constexpr V Size() const { return Max - Min; }
        constexpr V HalfExtents() const { return Max / 2 - Min / 2; }
        constexpr T Measure() const
        {
            if (!IsValid())
            {
                return 0;
            }
            T result = 1;
            for (size_t i = 0; i < N; ++i)
            {
                result *= Max[i] - Min[i];
            }
            return result;
        }
        constexpr T Area() const
            requires(N == 2)
        {
            return Measure();
        }
        constexpr T Volume() const
            requires(N == 3)
        {
            return Measure();
        }
        constexpr bool Contains(V point) const
        {
            return IsValid() && point.IsFinite() && point.Clamp(Min, Max) == point;
        }
        constexpr bool Contains(const TBounds& b) const { return b.IsValid() && Contains(b.Min) && Contains(b.Max); }
        constexpr bool Intersects(const TBounds& b) const
        {
            return IsValid() && b.IsValid() && TBounds(V::Max(Min, b.Min), V::Min(Max, b.Max)).IsValid();
        }
        constexpr bool Overlaps(const TBounds& b) const
        {
            if (!IsValid() || !b.IsValid())
            {
                return false;
            }
            for (size_t i = 0; i < N; ++i)
            {
                if (!(Math::Max(Min[i], b.Min[i]) < Math::Min(Max[i], b.Max[i])))
                {
                    return false;
                }
            }
            return true;
        }
        constexpr bool TryIntersection(const TBounds& b, TBounds& result) const
        {
            if (!Intersects(b))
            {
                return false;
            }
            result = {V::Max(Min, b.Min), V::Min(Max, b.Max)};
            return true;
        }
        constexpr TBounds Union(const TBounds& b) const { return {V::Min(Min, b.Min), V::Max(Max, b.Max)}; }
        constexpr TBounds Expanded(T amount) const
        {
            return {V::Min(Min - amount, Centre()), V::Max(Max + amount, Centre())};
        }
        constexpr TBounds Translated(V offset) const { return {Min + offset, Max + offset}; }
        constexpr V ClosestPoint(V point) const
        {
            if (!IsValid())
            {
                throw std::domain_error("Invalid bounds");
            }
            return point.Clamp(Min, Max);
        }
        constexpr T DistanceSquared(V point) const { return point.DistanceSquared(ClosestPoint(point)); }
        T Distance(V point) const { return point.Distance(ClosestPoint(point)); }
    };

    template <std::floating_point T, size_t N>
    struct TRayHit
    {
        TVector<T, N> Position{}, Normal{};
        T Distance{};
    };

    template <std::floating_point T, size_t N>
    struct TRay
    {
        using V = TVector<T, N>;
        V Origin{};
        V Direction = V::Right();
        constexpr TRay() = default;
        TRay(V origin, V direction) : Origin(origin)
        {
            if (!origin.IsFinite() || !direction.TryNormalize(Direction))
            {
                throw std::domain_error("Invalid ray");
            }
        }
        template <typename U>
        explicit TRay(const TRay<U, N>& other) : TRay(V(other.Origin), V(other.Direction))
        {
        }
        static bool TryFromDirection(V origin, V direction, TRay& result)
        {
            V unit;
            if (!origin.IsFinite() || !direction.TryNormalize(unit))
            {
                return false;
            }
            result.Origin = origin;
            result.Direction = unit;
            return true;
        }
        bool IsValid() const { return Origin.IsFinite() && Direction.IsNormalized(); }
        constexpr V PointAt(T distance) const { return Origin + Direction * distance; }
        T ClosestDistance(V point) const { return Math::Max(T(0), (point - Origin).Dot(Direction)); }
        V ClosestPoint(V point) const { return PointAt(ClosestDistance(point)); }
        T DistanceSquared(V point) const { return point.DistanceSquared(ClosestPoint(point)); }
        T Distance(V point) const { return point.Distance(ClosestPoint(point)); }
    };

    template <std::floating_point T, size_t N>
    struct TSegment
    {
        using V = TVector<T, N>;
        V Start{}, End{};
        constexpr TSegment() = default;
        constexpr TSegment(V start, V end) : Start(start), End(end) {}
        template <typename U>
        constexpr explicit TSegment(const TSegment<U, N>& other) : Start(other.Start), End(other.End)
        {
        }
        constexpr bool IsValid() const { return Start.IsFinite() && End.IsFinite(); }
        constexpr V Centre() const { return V::Lerp(Start, End, T(0.5)); }
        constexpr T LengthSquared() const { return Start.DistanceSquared(End); }
        T Length() const { return Start.Distance(End); }
        V Direction() const { return (End - Start).Normalized(); }
        constexpr V PointAt(T t) const { return V::Lerp(Start, End, t); }
        constexpr TBounds<T, N> GetBounds() const { return TBounds<T, N>::FromPoints(Start, End); }
        V ClosestPoint(V point) const
        {
            using W = Math::Detail::QueryReal<T>;
            using WideVector = TVector<W, N>;
            if (point == Start || Start == End)
            {
                return Start;
            }
            if (point == End)
            {
                return End;
            }
            const WideVector direction = WideVector(End) - WideVector(Start);
            const W length = direction.Length();
            if (!(length > 0) || !Math::IsFinite(length))
            {
                return Start;
            }
            const W parameter = (WideVector(point) - WideVector(Start)).Dot(direction / length) / length;
            if (parameter <= 0)
            {
                return Start;
            }
            if (parameter >= 1)
            {
                return End;
            }
            return V(WideVector::Lerp(WideVector(Start), WideVector(End), parameter));
        }
        T DistanceSquared(V point) const { return point.DistanceSquared(ClosestPoint(point)); }
        T Distance(V point) const { return point.Distance(ClosestPoint(point)); }
        bool Contains(V point, T tolerance = Math::Tolerance<T>) const
        {
            return IsValid() && Distance(point) <= tolerance;
        }
    };

    template <std::floating_point T, size_t N>
    struct TBall
    {
        using V = TVector<T, N>;
        V Centre{};
        T Radius{};
        constexpr TBall() = default;
        constexpr TBall(V centre, T radius) : Centre(centre), Radius(radius) {}
        template <typename U>
        constexpr explicit TBall(const TBall<U, N>& other)
            : Centre(other.Centre), Radius(Math::Detail::ComponentCast<T>(other.Radius))
        {
        }
        constexpr bool IsValid() const { return Centre.IsFinite() && Math::IsFinite(Radius) && Radius >= 0; }
        constexpr T Area() const
            requires(N == 2)
        {
            return Math::Pi<T> * Radius * Radius;
        }
        constexpr T Circumference() const
            requires(N == 2)
        {
            return Math::TwoPi<T> * Radius;
        }
        constexpr T SurfaceArea() const
            requires(N == 3)
        {
            return 4 * Math::Pi<T> * Radius * Radius;
        }
        constexpr T Volume() const
            requires(N == 3)
        {
            return T(4) / 3 * Math::Pi<T> * Radius * Radius * Radius;
        }
        constexpr TBounds<T, N> GetBounds() const { return {Centre - Radius, Centre + Radius}; }
        bool Contains(V point) const { return IsValid() && Centre.Distance(point) <= Radius; }
        V ClosestPoint(V point) const
        {
            if (!IsValid())
            {
                throw std::domain_error("Invalid circle or sphere");
            }
            return Centre + (point - Centre).ClampMagnitude(Radius);
        }
        T Distance(V point) const { return point.Distance(ClosestPoint(point)); }
        T DistanceSquared(V point) const { return point.DistanceSquared(ClosestPoint(point)); }
        bool Intersects(const TBall& b) const
        {
            return IsValid() && b.IsValid() && Centre.Distance(b.Centre) <= Radius + b.Radius;
        }
        bool Intersects(const TBounds<T, N>& b) const
        {
            return IsValid() && b.IsValid() && b.Distance(Centre) <= Radius;
        }
    };

    template <std::floating_point T, size_t N>
    struct TCapsule
    {
        using V = TVector<T, N>;
        V Start{}, End{};
        T Radius{};
        constexpr TCapsule() = default;
        constexpr TCapsule(V start, V end, T radius) : Start(start), End(end), Radius(radius) {}
        template <typename U>
        constexpr explicit TCapsule(const TCapsule<U, N>& other)
            : Start(other.Start), End(other.End), Radius(Math::Detail::ComponentCast<T>(other.Radius))
        {
        }
        constexpr bool IsValid() const
        {
            return Start.IsFinite() && End.IsFinite() && Math::IsFinite(Radius) && Radius >= 0;
        }
        constexpr TSegment<T, N> Axis() const { return {Start, End}; }
        constexpr TBounds<T, N> GetBounds() const { return Axis().GetBounds().Expanded(Radius); }
        bool Contains(V point) const { return IsValid() && Axis().Distance(point) <= Radius; }
        V ClosestPoint(V point) const { return TBall<T, N>(Axis().ClosestPoint(point), Radius).ClosestPoint(point); }
        T Distance(V point) const { return point.Distance(ClosestPoint(point)); }
        T DistanceSquared(V point) const { return point.DistanceSquared(ClosestPoint(point)); }
        bool Intersects(const TBall<T, N>& b) const
        {
            return IsValid() && b.IsValid() && Axis().Distance(b.Centre) <= Radius + b.Radius;
        }
    };

    template <std::floating_point T>
    struct TPlane
    {
        using V = TVector3<T>;
        V Normal = V::Up();
        T Offset{};
        constexpr TPlane() = default;
        TPlane(V normal, T offset)
        {
            if (!TryFromNormalOffset(normal, offset, *this))
            {
                throw std::domain_error("Invalid plane");
            }
        }
        static bool TryFromNormalOffset(V normal, T offset, TPlane& result)
        {
            V unit;
            if (!normal.TryNormalize(unit) || !Math::IsFinite(offset))
            {
                return false;
            }
            const V absolute = normal.Abs();
            const T scale = Math::Max(absolute.X, Math::Max(absolute.Y, absolute.Z));
            const T scaledLength = (normal / scale).Length();
            const T normalizedOffset = (offset / scaledLength) / scale;
            if (!Math::IsFinite(normalizedOffset))
            {
                return false;
            }
            result.Normal = unit;
            result.Offset = normalizedOffset;
            return true;
        }
        template <typename U>
        explicit TPlane(const TPlane<U>& other) : TPlane(V(other.Normal), Math::Detail::ComponentCast<T>(other.Offset))
        {
        }
        static TPlane FromPointNormal(V point, V normal)
        {
            TPlane result;
            if (!TryFromPointNormal(point, normal, result))
            {
                throw std::domain_error("Invalid plane point or normal");
            }
            return result;
        }
        static bool TryFromPointNormal(V point, V normal, TPlane& result)
        {
            V unit;
            if (!point.IsFinite() || !normal.TryNormalize(unit))
            {
                return false;
            }
            const T offset = unit.Dot(point);
            if (!Math::IsFinite(offset))
            {
                return false;
            }
            result.Normal = unit;
            result.Offset = offset;
            return true;
        }
        static TPlane FromPoints(V a, V b, V c) { return FromPointNormal(a, (b - a).Cross(c - a)); }
        bool IsValid() const { return Normal.IsNormalized() && Math::IsFinite(Offset); }
        constexpr T SignedDistance(V point) const { return Normal.Dot(point) - Offset; }
        constexpr T Distance(V point) const { return Math::Abs(SignedDistance(point)); }
        constexpr T DistanceSquared(V point) const { return SignedDistance(point) * SignedDistance(point); }
        constexpr V ClosestPoint(V point) const { return point - Normal * SignedDistance(point); }
        bool Contains(V point, T tolerance = Math::Tolerance<T>) const
        {
            return IsValid() && Distance(point) <= tolerance;
        }
        bool Intersects(const TBall<T, 3>& b) const
        {
            return IsValid() && b.IsValid() && Distance(b.Centre) <= b.Radius;
        }
        bool Intersects(const TBounds<T, 3>& b) const
        {
            return IsValid() && b.IsValid() && Distance(b.Centre()) <= Normal.Abs().Dot(b.HalfExtents());
        }
    };

    template <std::floating_point T, size_t N>
    struct TTriangle
    {
        using V = TVector<T, N>;
        V A{}, B{}, C{};
        constexpr TTriangle() = default;
        constexpr TTriangle(V a, V b, V c) : A(a), B(b), C(c) {}
        template <typename U>
        constexpr explicit TTriangle(const TTriangle<U, N>& other) : A(other.A), B(other.B), C(other.C)
        {
        }
        constexpr bool IsFinite() const { return A.IsFinite() && B.IsFinite() && C.IsFinite(); }
        T Area() const
        {
            if constexpr (N == 2)
            {
                return Math::Abs((B - A).Cross(C - A)) / 2;
            }
            else
            {
                return (B - A).Cross(C - A).Length() / 2;
            }
        }
        bool IsValid() const { return IsFinite() && Area() > 0 && Math::IsFinite(Area()); }
        constexpr V Centre() const { return A / 3 + B / 3 + C / 3; }
        V Normal() const
            requires(N == 3)
        {
            return (B - A).Cross(C - A).Normalized();
        }
        constexpr TBounds<T, N> GetBounds() const { return {V::Min(A, V::Min(B, C)), V::Max(A, V::Max(B, C))}; }
        bool TryBarycentric(V point, TVector3<T>& result) const
        {
            const auto ab = B - A, ac = C - A, ap = point - A;
            const T d00 = ab.Dot(ab), d01 = ab.Dot(ac), d11 = ac.Dot(ac), d20 = ap.Dot(ab), d21 = ap.Dot(ac);
            const T denominator = d00 * d11 - d01 * d01;
            if (!(denominator > 0) || !Math::IsFinite(denominator))
            {
                return false;
            }
            const T v = (d11 * d20 - d01 * d21) / denominator;
            const T w = (d00 * d21 - d01 * d20) / denominator;
            const TVector3<T> weights(1 - v - w, v, w);
            if (!weights.IsFinite())
            {
                return false;
            }
            result = weights;
            return true;
        }
        TVector3<T> Barycentric(V point) const
        {
            TVector3<T> weights;
            if (!TryBarycentric(point, weights))
            {
                throw std::domain_error("Degenerate triangle");
            }
            return weights;
        }
        constexpr V PointAt(TVector3<T> weights) const { return A * weights.X + B * weights.Y + C * weights.Z; }
        bool Contains(V point, T tolerance = Math::Tolerance<T>) const
        {
            TVector3<T> weights;
            if (!(tolerance >= 0) || !TryBarycentric(point, weights) || weights.X < -tolerance ||
                weights.Y < -tolerance || weights.Z < -tolerance)
            {
                return false;
            }
            if constexpr (N == 3)
            {
                return Math::Abs(PlaneNormalAndDistance(point).second) <= tolerance;
            }
            return true;
        }
        V ClosestPoint(V point) const
        {
            TVector3<T> weights;
            if (TryBarycentric(point, weights) && weights.X >= 0 && weights.Y >= 0 && weights.Z >= 0)
            {
                if constexpr (N == 3)
                {
                    const auto [normal, distance] = PlaneNormalAndDistance(point);
                    if (distance == 0)
                    {
                        return point;
                    }
                    using WideVector = TVector3<Math::Detail::QueryReal<T>>;
                    return V(WideVector(point) - normal * distance);
                }
                return point;
            }
            const V a = TSegment<T, N>(A, B).ClosestPoint(point), b = TSegment<T, N>(B, C).ClosestPoint(point),
                    c = TSegment<T, N>(C, A).ClosestPoint(point);
            const T da = a.DistanceSquared(point), db = b.DistanceSquared(point), dc = c.DistanceSquared(point);
            return da <= db && da <= dc ? a : db <= dc ? b : c;
        }
        T Distance(V point) const { return point.Distance(ClosestPoint(point)); }
        T DistanceSquared(V point) const { return point.DistanceSquared(ClosestPoint(point)); }

    private:
        auto PlaneNormalAndDistance(V point) const
            requires(N == 3)
        {
            using W = Math::Detail::QueryReal<T>;
            using WideVector = TVector3<W>;
            const WideVector cross = (WideVector(B) - WideVector(A)).Cross(WideVector(C) - WideVector(A));
            const WideVector offset = WideVector(point) - WideVector(A);
            const WideVector normal = cross.Normalized();
            // Test exact coplanarity before normalization introduces rounding.
            if (offset.Dot(cross) == 0)
            {
                return std::pair{normal, W(0)};
            }
            return std::pair{normal, offset.Dot(normal)};
        }
    };

    template <std::floating_point T, size_t N>
    struct TOrientedBox
    {
        using V = TVector<T, N>;
        using R = std::conditional_t<N == 2, T, TQuaternion<T>>;
        V Centre{}, HalfExtents{};
        R Rotation{};
        constexpr TOrientedBox() = default;
        constexpr TOrientedBox(V centre, V halfExtents, R rotation = {})
            : Centre(centre), HalfExtents(halfExtents), Rotation(rotation)
        {
        }
        template <typename U>
        constexpr explicit TOrientedBox(const TOrientedBox<U, N>& other)
            : Centre(other.Centre), HalfExtents(other.HalfExtents), Rotation(R(other.Rotation))
        {
        }
        bool IsValid() const
        {
            if (!Centre.IsFinite() || !HalfExtents.IsFinite() || V::Max(HalfExtents, V{}) != HalfExtents)
            {
                return false;
            }
            if constexpr (N == 2)
            {
                return Math::IsFinite(Rotation);
            }
            else
            {
                R unit;
                return Rotation.TryNormalize(unit);
            }
        }
        V RotateDirection(V direction) const
        {
            if constexpr (N == 2)
            {
                return direction.Rotated(Rotation);
            }
            else
            {
                return Rotation.Rotate(direction);
            }
        }
        V InverseRotateDirection(V direction) const
        {
            if constexpr (N == 2)
            {
                return direction.Rotated(-Rotation);
            }
            else
            {
                return Rotation.Conjugate().Rotate(direction);
            }
        }
        V LocalPoint(V point) const { return InverseRotateDirection(point - Centre); }
        bool Contains(V point) const
        {
            return IsValid() && TBounds<T, N>(-HalfExtents, HalfExtents).Contains(LocalPoint(point));
        }
        V ClosestPoint(V point) const
        {
            if (!IsValid())
            {
                throw std::domain_error("Invalid oriented box");
            }
            return Centre + RotateDirection(LocalPoint(point).Clamp(-HalfExtents, HalfExtents));
        }
        T Distance(V point) const { return point.Distance(ClosestPoint(point)); }
        T DistanceSquared(V point) const { return point.DistanceSquared(ClosestPoint(point)); }
        TBounds<T, N> GetBounds() const
        {
            V extent{};
            for (size_t i = 0; i < N; ++i)
            {
                extent += RotateDirection(V::Axis(i)).Abs() * HalfExtents[i];
            }
            return {Centre - extent, Centre + extent};
        }
    };

    template <typename T>
    using TBounds2 = TBounds<T, 2>;
    template <typename T>
    using TBounds3 = TBounds<T, 3>;
    template <typename T>
    using TRay2 = TRay<T, 2>;
    template <typename T>
    using TRay3 = TRay<T, 3>;
    template <typename T>
    using TRayHit2 = TRayHit<T, 2>;
    template <typename T>
    using TRayHit3 = TRayHit<T, 3>;
    template <typename T>
    using TSegment2 = TSegment<T, 2>;
    template <typename T>
    using TSegment3 = TSegment<T, 3>;
    template <typename T>
    using TCircle = TBall<T, 2>;
    template <typename T>
    using TSphere = TBall<T, 3>;
    template <typename T>
    using TCapsule2 = TCapsule<T, 2>;
    template <typename T>
    using TCapsule3 = TCapsule<T, 3>;
    template <typename T>
    using TTriangle2 = TTriangle<T, 2>;
    template <typename T>
    using TTriangle3 = TTriangle<T, 3>;
    template <typename T>
    using TOrientedBox2 = TOrientedBox<T, 2>;
    template <typename T>
    using TOrientedBox3 = TOrientedBox<T, 3>;
    using Bounds2F = TBounds2<float32>;
    using Bounds2D = TBounds2<float64>;
    using Bounds2 = Bounds2F;
    using Bounds3F = TBounds3<float32>;
    using Bounds3D = TBounds3<float64>;
    using Bounds3 = Bounds3F;
    using Ray2F = TRay2<float32>;
    using Ray2D = TRay2<float64>;
    using Ray2 = Ray2F;
    using Ray3F = TRay3<float32>;
    using Ray3D = TRay3<float64>;
    using Ray3 = Ray3F;
    using RayHit2F = TRayHit2<float32>;
    using RayHit2D = TRayHit2<float64>;
    using RayHit2 = RayHit2F;
    using RayHit3F = TRayHit3<float32>;
    using RayHit3D = TRayHit3<float64>;
    using RayHit3 = RayHit3F;
    using Segment2F = TSegment2<float32>;
    using Segment2D = TSegment2<float64>;
    using Segment2 = Segment2F;
    using Segment3F = TSegment3<float32>;
    using Segment3D = TSegment3<float64>;
    using Segment3 = Segment3F;
    using CircleF = TCircle<float32>;
    using CircleD = TCircle<float64>;
    using Circle = CircleF;
    using SphereF = TSphere<float32>;
    using SphereD = TSphere<float64>;
    using Sphere = SphereF;
    using Capsule2F = TCapsule2<float32>;
    using Capsule2D = TCapsule2<float64>;
    using Capsule2 = Capsule2F;
    using Capsule3F = TCapsule3<float32>;
    using Capsule3D = TCapsule3<float64>;
    using Capsule3 = Capsule3F;
    using Triangle2F = TTriangle2<float32>;
    using Triangle2D = TTriangle2<float64>;
    using Triangle2 = Triangle2F;
    using Triangle3F = TTriangle3<float32>;
    using Triangle3D = TTriangle3<float64>;
    using Triangle3 = Triangle3F;
    using PlaneF = TPlane<float32>;
    using PlaneD = TPlane<float64>;
    using Plane = PlaneF;
    using OrientedBox2F = TOrientedBox2<float32>;
    using OrientedBox2D = TOrientedBox2<float64>;
    using OrientedBox2 = OrientedBox2F;
    using OrientedBox3F = TOrientedBox3<float32>;
    using OrientedBox3D = TOrientedBox3<float64>;
    using OrientedBox3 = OrientedBox3F;
} // namespace Loom
