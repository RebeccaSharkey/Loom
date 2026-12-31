// © 2025 Ctrl Alt Delete Games. All rights reserved.

#pragma once

#include "Vector.h"
#include <span>
#include <vector>

namespace Loom
{
    enum class SplineKind
    {
        Linear,
        QuadraticBezier,
        CubicBezier,
        CatmullRom,
        CubicHermite
    };

    template <std::floating_point T, size_t N>
    struct TSplineSegment
    {
        using V = TVector<T, N>;
        SplineKind Kind = SplineKind::Linear;
        V A{}, B{}, C{}, D{};

        static constexpr TSplineSegment Linear(V start, V end) { return {SplineKind::Linear, start, end, {}, {}}; }
        static constexpr TSplineSegment QuadraticBezier(V start, V control, V end)
        {
            return {SplineKind::QuadraticBezier, start, control, end, {}};
        }
        static constexpr TSplineSegment CubicBezier(V start, V control1, V control2, V end)
        {
            return {SplineKind::CubicBezier, start, control1, control2, end};
        }
        static constexpr TSplineSegment CatmullRom(V previous, V start, V end, V next)
        {
            return {SplineKind::CatmullRom, previous, start, end, next};
        }
        static constexpr TSplineSegment CubicHermite(V start, V end, V startTangent, V endTangent)
        {
            return {SplineKind::CubicHermite, start, end, startTangent, endTangent};
        }
        constexpr bool IsFinite() const { return A.IsFinite() && B.IsFinite() && C.IsFinite() && D.IsFinite(); }
        constexpr bool IsValid() const
        {
            return IsFinite() && Kind >= SplineKind::Linear && Kind <= SplineKind::CubicHermite;
        }
        constexpr V Evaluate(T t) const
        {
            t = Math::Saturate(t);
            const T u = 1 - t;
            switch (Kind)
            {
            case SplineKind::Linear:
                return V::Lerp(A, B, t);
            case SplineKind::QuadraticBezier:
                return V::Lerp(V::Lerp(A, B, t), V::Lerp(B, C, t), t);
            case SplineKind::CubicBezier:
                return V::Lerp(QuadraticBezier(A, B, C).Evaluate(t), QuadraticBezier(B, C, D).Evaluate(t), t);
            case SplineKind::CatmullRom:
                return CubicHermite(B, C, (C - A) / 2, (D - B) / 2).Evaluate(t);
            case SplineKind::CubicHermite:
                return A * ((1 + 2 * t) * u * u) + B * (t * t * (3 - 2 * t)) + C * (t * u * u) - D * (t * t * u);
            }
            throw std::domain_error("Unknown spline kind");
        }
        constexpr V Derivative(T t) const
        {
            t = Math::Saturate(t);
            const T u = 1 - t;
            switch (Kind)
            {
            case SplineKind::Linear:
                return B - A;
            case SplineKind::QuadraticBezier:
                return 2 * V::Lerp(B - A, C - B, t);
            case SplineKind::CubicBezier:
                return 3 * (u * u * (B - A) + 2 * u * t * (C - B) + t * t * (D - C));
            case SplineKind::CatmullRom:
                return CubicHermite(B, C, (C - A) / 2, (D - B) / 2).Derivative(t);
            case SplineKind::CubicHermite:
                return 6 * t * u * (B - A) + u * (1 - 3 * t) * C + t * (3 * t - 2) * D;
            }
            throw std::domain_error("Unknown spline kind");
        }
        V Tangent(T t) const { return Derivative(t).Normalized(); }
        T ApproximateLength(size_t samples = 32) const
        {
            if (samples == 0)
            {
                throw std::invalid_argument("Spline sample count must be positive");
            }
            V previous = Evaluate(0);
            T result = 0;
            for (size_t i = 0; i < samples; ++i)
            {
                const V point = Evaluate(T(i + 1) / T(samples));
                result += point.Distance(previous);
                previous = point;
            }
            return result;
        }
    };

    template <std::floating_point T, size_t N>
    struct TSpline
    {
        using V = TVector<T, N>;
        using Segment = TSplineSegment<T, N>;
        std::vector<Segment> Segments;
        bool bClosed = false;
        TSpline() = default;
        explicit TSpline(std::vector<Segment> segments, bool bClosed = false)
            : Segments(std::move(segments)), bClosed(bClosed)
        {
        }
        static TSpline Linear(std::span<const V> points, bool bClosed = false)
        {
            TSpline result;
            result.bClosed = bClosed;
            for (size_t i = 1; i < points.size(); ++i)
            {
                result.Segments.push_back(Segment::Linear(points[i - 1], points[i]));
            }
            if (bClosed && points.size() >= 2)
            {
                result.Segments.push_back(Segment::Linear(points.back(), points.front()));
            }
            return result;
        }
        static TSpline CatmullRom(std::span<const V> points, bool bClosed = false)
        {
            TSpline result;
            result.bClosed = bClosed;
            const size_t count = points.size();
            if (count < 2)
            {
                return result;
            }
            for (size_t i = 0; i < (bClosed ? count : count - 1); ++i)
            {
                const size_t previous = i == 0 ? (bClosed ? count - 1 : 0) : i - 1;
                const size_t next = bClosed ? (i + 2) % count : Math::Min(i + 2, count - 1);
                result.Segments.push_back(
                    Segment::CatmullRom(points[previous], points[i], points[(i + 1) % count], points[next]));
            }
            return result;
        }
        bool IsValid(T tolerance = Math::Tolerance<T>) const
        {
            if (Segments.empty())
            {
                return false;
            }
            for (size_t i = 0; i < Segments.size(); ++i)
            {
                if (!Segments[i].IsValid())
                {
                    return false;
                }
                if ((i + 1 < Segments.size() || bClosed) &&
                    Segments[i].Evaluate(1).Distance(Segments[(i + 1) % Segments.size()].Evaluate(0)) > tolerance)
                {
                    return false;
                }
            }
            return true;
        }
        V Evaluate(T t) const
        {
            const auto [index, local] = Parameter(t);
            return Segments[index].Evaluate(local);
        }
        V Derivative(T t) const
        {
            const auto [index, local] = Parameter(t);
            return Segments[index].Derivative(local) * T(Segments.size());
        }
        V Tangent(T t) const { return Derivative(t).Normalized(); }
        T ApproximateLength(size_t samplesPerSegment = 32) const
        {
            T length = 0;
            for (const auto& segment : Segments)
            {
                length += segment.ApproximateLength(samplesPerSegment);
            }
            return length;
        }
        V PointAtDistance(T distance, size_t samplesPerSegment = 32) const
        {
            if (Segments.empty() || samplesPerSegment == 0 || !Math::IsFinite(distance))
            {
                throw std::domain_error("Invalid spline or distance");
            }
            const T length = ApproximateLength(samplesPerSegment);
            if (!Math::IsFinite(length))
            {
                throw std::domain_error("Non-finite spline length");
            }
            distance = bClosed && length > 0 ? Math::Mod(distance, length) : Math::Clamp(distance, T(0), length);
            for (const auto& segment : Segments)
            {
                V previous = segment.Evaluate(0);
                for (size_t i = 0; i < samplesPerSegment; ++i)
                {
                    const T t = T(i + 1) / T(samplesPerSegment);
                    const V point = segment.Evaluate(t);
                    const T step = previous.Distance(point);
                    if (distance <= step)
                    {
                        const T fraction = step > 0 ? distance / step : T(0);
                        return segment.Evaluate((T(i) + fraction) / T(samplesPerSegment));
                    }
                    distance -= step;
                    previous = point;
                }
            }
            return Segments.back().Evaluate(1);
        }

    private:
        std::pair<size_t, T> Parameter(T t) const
        {
            if (Segments.empty() || !Math::IsFinite(t))
            {
                throw std::domain_error("Invalid spline parameter");
            }
            const T scaled = (bClosed ? Math::Mod(t, T(1)) : Math::Saturate(t)) * T(Segments.size());
            if (scaled >= T(Segments.size()))
            {
                return {Segments.size() - 1, 1};
            }
            const size_t index = static_cast<size_t>(scaled);
            return {index, scaled - T(index)};
        }
    };

    template <typename T>
    using TSpline2 = TSpline<T, 2>;
    template <typename T>
    using TSpline3 = TSpline<T, 3>;
    template <typename T>
    using TSplineSegment2 = TSplineSegment<T, 2>;
    template <typename T>
    using TSplineSegment3 = TSplineSegment<T, 3>;
    using Spline2F = TSpline2<float32>;
    using Spline2D = TSpline2<float64>;
    using Spline2 = Spline2F;
    using Spline3F = TSpline3<float32>;
    using Spline3D = TSpline3<float64>;
    using Spline3 = Spline3F;
    using SplineSegment2F = TSplineSegment2<float32>;
    using SplineSegment2D = TSplineSegment2<float64>;
    using SplineSegment2 = SplineSegment2F;
    using SplineSegment3F = TSplineSegment3<float32>;
    using SplineSegment3D = TSplineSegment3<float64>;
    using SplineSegment3 = SplineSegment3F;
} // namespace Loom

namespace Loom::Math
{
    template <std::floating_point T, size_t N>
    auto Evaluate(const TSpline<T, N>& spline, std::type_identity_t<T> t)
    {
        return spline.Evaluate(t);
    }
    template <std::floating_point T, size_t N>
    auto Tangent(const TSpline<T, N>& spline, std::type_identity_t<T> t)
    {
        return spline.Tangent(t);
    }
    template <std::floating_point T, size_t N>
    auto Evaluate(const TSplineSegment<T, N>& segment, std::type_identity_t<T> t)
    {
        return segment.Evaluate(t);
    }
    template <std::floating_point T, size_t N>
    auto Tangent(const TSplineSegment<T, N>& segment, std::type_identity_t<T> t)
    {
        return segment.Tangent(t);
    }
} // namespace Loom::Math
