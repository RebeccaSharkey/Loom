// © 2025 Ctrl Alt Delete Games. All rights reserved.

#pragma once

#include "Vector.h"

namespace Loom
{
    template <typename T>
    struct TRect
    {
        using V = TVector2<T>;
        using Wide = std::conditional_t<std::integral<T>, int64, T>;
        using Real = typename V::Real;
        using RealVector = typename V::RealVector;

        V Position{};
        V Size{};

        constexpr TRect() = default;
        constexpr TRect(V position, V size) : Position(position), Size(size) {}
        constexpr TRect(T x, T y, T width, T height) : Position(x, y), Size(width, height) {}
        template <typename U>
        constexpr explicit TRect(const TRect<U>& other) : Position(other.Position), Size(other.Size)
        {
        }
        constexpr bool operator==(const TRect&) const = default;
        constexpr Wide Left() const { return Position.X; }
        constexpr Wide Top() const { return Position.Y; }
        constexpr Wide Right() const { return Wide(Position.X) + Size.X; }
        constexpr Wide Bottom() const { return Wide(Position.Y) + Size.Y; }
        constexpr RealVector TopLeft() const { return {Real(Left()), Real(Top())}; }
        constexpr RealVector TopRight() const { return {Real(Right()), Real(Top())}; }
        constexpr RealVector BottomLeft() const { return {Real(Left()), Real(Bottom())}; }
        constexpr RealVector BottomRight() const { return {Real(Right()), Real(Bottom())}; }
        constexpr RealVector Centre() const { return RealVector(Position) + RealVector(Size) / 2; }
        constexpr bool IsFinite() const
        {
            return Position.IsFinite() && Size.IsFinite() && Math::IsFinite(Real(Right())) &&
                   Math::IsFinite(Real(Bottom()));
        }
        constexpr bool IsValid() const { return IsFinite() && Size.X >= 0 && Size.Y >= 0; }
        constexpr bool IsEmpty() const { return IsValid() && (Size.X == 0 || Size.Y == 0); }
        constexpr Wide Area() const { return IsValid() ? Wide(Size.X) * Size.Y : Wide(0); }
        constexpr bool Contains(const V& point) const
        {
            return IsValid() && point.X >= Left() && point.X < Right() && point.Y >= Top() && point.Y < Bottom();
        }
        constexpr bool Contains(const TRect& b) const
        {
            return IsValid() && b.IsValid() && b.Left() >= Left() && b.Right() <= Right() && b.Top() >= Top() &&
                   b.Bottom() <= Bottom();
        }
        constexpr bool Overlaps(const TRect& b) const
        {
            return IsValid() && b.IsValid() && Math::Max(Left(), b.Left()) < Math::Min(Right(), b.Right()) &&
                   Math::Max(Top(), b.Top()) < Math::Min(Bottom(), b.Bottom());
        }
        static constexpr TRect FromPoints(const V& a, const V& b)
        {
            return FromEdges(Math::Min(a.X, b.X), Math::Min(a.Y, b.Y), Math::Max(a.X, b.X), Math::Max(a.Y, b.Y));
        }
        static constexpr TRect FromCentre(const V& centre, const V& size)
            requires(std::floating_point<T>)
        {
            return {centre - size / 2, size};
        }
        constexpr TRect Normalized() const
        {
            return FromEdges(Math::Min(Left(), Right()), Math::Min(Top(), Bottom()), Math::Max(Left(), Right()),
                             Math::Max(Top(), Bottom()));
        }
        constexpr TRect Intersection(const TRect& b) const
        {
            RequireValid();
            b.RequireValid();
            const Wide left = Math::Max(Left(), b.Left()), top = Math::Max(Top(), b.Top());
            return FromEdges(left, top, Math::Max(left, Math::Min(Right(), b.Right())),
                             Math::Max(top, Math::Min(Bottom(), b.Bottom())));
        }
        constexpr TRect Union(const TRect& b) const
        {
            RequireValid();
            b.RequireValid();
            return FromEdges(Math::Min(Left(), b.Left()), Math::Min(Top(), b.Top()), Math::Max(Right(), b.Right()),
                             Math::Max(Bottom(), b.Bottom()));
        }
        constexpr TRect Translated(const V& offset) const
        {
            RequireValid();
            return FromEdges(Left() + offset.X, Top() + offset.Y, Right() + offset.X, Bottom() + offset.Y);
        }
        constexpr TRect Expanded(T amount) const
        {
            RequireValid();
            const Wide centreX = Left() + Wide(Size.X) / 2, centreY = Top() + Wide(Size.Y) / 2;
            const Wide left = amount < 0 ? Math::Min(Left() - Wide(amount), centreX) : Left() - Wide(amount);
            const Wide top = amount < 0 ? Math::Min(Top() - Wide(amount), centreY) : Top() - Wide(amount);
            const Wide right = amount < 0 ? Math::Max(Right() + Wide(amount), centreX) : Right() + Wide(amount);
            const Wide bottom = amount < 0 ? Math::Max(Bottom() + Wide(amount), centreY) : Bottom() + Wide(amount);
            return FromEdges(left, top, right, bottom);
        }
        constexpr RealVector ClosestPoint(const RealVector& point) const
        {
            RequireValid();
            return point.Clamp(TopLeft(), BottomRight());
        }
        constexpr Real DistanceSquared(const RealVector& point) const
        {
            return point.DistanceSquared(ClosestPoint(point));
        }
        Real Distance(const RealVector& point) const { return point.Distance(ClosestPoint(point)); }
        constexpr RealVector ClosestPoint(const V& point) const
            requires(std::integral<T>)
        {
            return ClosestPoint(RealVector(point));
        }
        constexpr Real DistanceSquared(const V& point) const
            requires(std::integral<T>)
        {
            return DistanceSquared(RealVector(point));
        }
        Real Distance(const V& point) const
            requires(std::integral<T>)
        {
            return Distance(RealVector(point));
        }

    private:
        constexpr void RequireValid() const
        {
            if (!IsValid())
            {
                throw std::domain_error("Invalid rectangle");
            }
        }
        static constexpr T Narrow(Wide value)
        {
            if (!Math::IsFinite(Real(value)) || value < (std::numeric_limits<T>::lowest)() ||
                value > (std::numeric_limits<T>::max)())
            {
                throw std::overflow_error("Rectangle cannot represent the result");
            }
            return T(value);
        }
        static constexpr TRect FromEdges(Wide left, Wide top, Wide right, Wide bottom)
        {
            return {Narrow(left), Narrow(top), Narrow(right - left), Narrow(bottom - top)};
        }
    };

    using RectF = TRect<float32>;
    using RectD = TRect<float64>;
    using Rect = RectF;
    using IntRect = TRect<int32>;
} // namespace Loom

namespace Loom::Math
{
    template <typename T>
    constexpr bool Contains(const TRect<T>& a, const TRect<T>& b)
    {
        return a.Contains(b);
    }
    template <typename T>
    constexpr bool Contains(const TRect<T>& a, const TVector2<T>& point)
    {
        return a.Contains(point);
    }
    template <typename T>
    constexpr bool Overlaps(const TRect<T>& a, const TRect<T>& b)
    {
        return a.Overlaps(b);
    }
    template <typename T>
    constexpr bool IsFinite(const TRect<T>& rect)
    {
        return rect.IsFinite();
    }
    template <typename T>
    constexpr bool IsValid(const TRect<T>& rect)
    {
        return rect.IsValid();
    }
    template <typename T>
    constexpr bool IsEmpty(const TRect<T>& rect)
    {
        return rect.IsEmpty();
    }
    template <typename T>
    constexpr auto Centre(const TRect<T>& rect)
    {
        return rect.Centre();
    }
    template <typename T>
    constexpr auto Area(const TRect<T>& rect)
    {
        return rect.Area();
    }
    template <typename T>
    constexpr auto Intersection(const TRect<T>& a, const TRect<T>& b)
    {
        return a.Intersection(b);
    }
    template <typename T>
    constexpr auto Union(const TRect<T>& a, const TRect<T>& b)
    {
        return a.Union(b);
    }
    template <typename T>
    constexpr auto Expanded(const TRect<T>& rect, std::type_identity_t<T> amount)
    {
        return rect.Expanded(amount);
    }
    template <typename T>
    constexpr auto Translated(const TRect<T>& rect, const TVector2<T>& offset)
    {
        return rect.Translated(offset);
    }
    template <typename T>
    constexpr auto Normalize(const TRect<T>& rect)
    {
        return rect.Normalized();
    }
    template <typename T, typename U>
        requires requires(const TRect<T>& rect, const TVector2<U>& point) { rect.ClosestPoint(point); }
    constexpr auto ClosestPoint(const TRect<T>& rect, const TVector2<U>& point)
    {
        return rect.ClosestPoint(point);
    }
    template <typename T, typename U>
        requires requires(const TRect<T>& rect, const TVector2<U>& point) { rect.Distance(point); }
    auto Distance(const TRect<T>& rect, const TVector2<U>& point)
    {
        return rect.Distance(point);
    }
    template <typename T, typename U>
        requires requires(const TRect<T>& rect, const TVector2<U>& point) { rect.DistanceSquared(point); }
    constexpr auto DistanceSquared(const TRect<T>& rect, const TVector2<U>& point)
    {
        return rect.DistanceSquared(point);
    }
} // namespace Loom::Math
