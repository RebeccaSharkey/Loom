// © 2025 Ctrl Alt Delete Games. All rights reserved.

#pragma once

#include "Intersection.h"
#include <algorithm>
#include <vector>

namespace Loom
{
    template <std::floating_point T>
    struct TPolygon2
    {
        using V = TVector2<T>;
        using IndexTriangle = std::array<size_t, 3>;
        std::vector<V> Vertices;
        TPolygon2() = default;
        explicit TPolygon2(std::span<const V> vertices) : Vertices(vertices.begin(), vertices.end()) {}
        explicit TPolygon2(std::vector<V> vertices) : Vertices(std::move(vertices)) {}

        T SignedArea() const
        {
            if (Vertices.size() < 3)
            {
                return 0;
            }
            T area = 0;
            const V origin = Vertices.front();
            for (size_t i = 1; i + 1 < Vertices.size(); ++i)
            {
                area += (Vertices[i] - origin).Cross(Vertices[i + 1] - origin);
            }
            return area / 2;
        }
        T Area() const { return Math::Abs(SignedArea()); }
        bool IsCounterClockwise() const { return SignedArea() > 0; }
        T Perimeter() const
        {
            T result = 0;
            for (size_t i = 0; i < Vertices.size(); ++i)
            {
                result += Edge(i).Length();
            }
            return result;
        }
        TSegment2<T> Edge(size_t index) const
        {
            const V a = Vertices.at(index);
            return {a, Vertices[(index + 1) % Vertices.size()]};
        }
        bool HasSelfIntersection() const
        {
            const size_t count = Vertices.size();
            for (size_t i = 0; i < count; ++i)
            {
                const auto edge = Edge(i);
                for (size_t j = i + 1; j < count; ++j)
                {
                    if (j == i + 1 || (i == 0 && j == count - 1))
                    {
                        continue;
                    }
                    if (Math::Intersects(edge, Edge(j)))
                    {
                        return true;
                    }
                }
            }
            return false;
        }
        bool IsValid() const
        {
            if (Vertices.size() < 3 || !(Area() > 0) || !Math::IsFinite(Area()))
            {
                return false;
            }
            for (size_t i = 0; i < Vertices.size(); ++i)
            {
                const auto edge = Edge(i);
                const auto next = Edge((i + 1) % Vertices.size());
                if (!edge.IsValid() || edge.Start == edge.End)
                {
                    return false;
                }
                const auto a = edge.End - edge.Start, b = next.End - next.Start;
                if (a.Cross(b) == 0 && a.Dot(b) < 0)
                {
                    return false;
                }
            }
            return !HasSelfIntersection();
        }
        bool IsConvex() const
        {
            if (!IsValid())
            {
                return false;
            }
            const int32 winding = Math::Sign(SignedArea());
            for (size_t i = 0; i < Vertices.size(); ++i)
            {
                const auto a = Edge(i), b = Edge((i + 1) % Vertices.size());
                if (Math::Sign((a.End - a.Start).Cross(b.End - b.Start)) * winding < 0)
                {
                    return false;
                }
            }
            return true;
        }
        V Centroid() const
        {
            RequireValid();
            const V origin = Vertices.front();
            V sum{};
            T weight = 0;
            for (size_t i = 1; i + 1 < Vertices.size(); ++i)
            {
                const V a = Vertices[i] - origin, b = Vertices[i + 1] - origin;
                const T cross = a.Cross(b);
                weight += cross;
                sum += (a + b) * cross;
            }
            return origin + sum / (3 * weight);
        }
        TBounds2<T> GetBounds() const { return TBounds2<T>::FromPoints(Vertices); }
        // Point queries assume a valid simple polygon; explicitly validate after editing vertices.
        bool Contains(V point) const
        {
            if (Vertices.size() < 3 || !point.IsFinite())
            {
                return false;
            }
            bool bInside = false;
            for (size_t i = 0; i < Vertices.size(); ++i)
            {
                const auto edge = Edge(i);
                const V a = edge.Start, b = edge.End;
                if (edge.Contains(point))
                {
                    return true;
                }
                if ((a.Y > point.Y) != (b.Y > point.Y))
                {
                    const T x = a.X + (point.Y - a.Y) * (b.X - a.X) / (b.Y - a.Y);
                    if (point.X < x)
                    {
                        bInside = !bInside;
                    }
                }
            }
            return bInside;
        }
        V ClosestPoint(V point) const
        {
            if (Vertices.empty())
            {
                throw std::domain_error("Empty polygon");
            }
            if (Contains(point))
            {
                return point;
            }
            V result = Vertices.front();
            T distance = result.DistanceSquared(point);
            for (size_t i = 0; i < Vertices.size(); ++i)
            {
                const V candidate = Edge(i).ClosestPoint(point);
                const T d = candidate.DistanceSquared(point);
                if (d < distance)
                {
                    result = candidate;
                    distance = d;
                }
            }
            return result;
        }
        T Distance(V point) const { return point.Distance(ClosestPoint(point)); }
        T DistanceSquared(V point) const { return point.DistanceSquared(ClosestPoint(point)); }
        bool Intersects(const TSegment2<T>& segment) const
        {
            if (Contains(segment.Start) || Contains(segment.End))
            {
                return true;
            }
            for (size_t i = 0; i < Vertices.size(); ++i)
            {
                if (Math::Intersects(Edge(i), segment))
                {
                    return true;
                }
            }
            return false;
        }
        bool Intersects(const TPolygon2& b) const
        {
            if (Vertices.empty() || b.Vertices.empty())
            {
                return false;
            }
            if (Contains(b.Vertices.front()) || b.Contains(Vertices.front()))
            {
                return true;
            }
            for (size_t i = 0; i < Vertices.size(); ++i)
            {
                if (b.Intersects(Edge(i)))
                {
                    return true;
                }
            }
            return false;
        }
        std::vector<IndexTriangle> Triangulate() const
        {
            RequireValid();
            std::vector<size_t> indices(Vertices.size());
            for (size_t i = 0; i < indices.size(); ++i)
            {
                indices[i] = i;
            }
            if (!IsCounterClockwise())
            {
                std::reverse(indices.begin(), indices.end());
            }
            // Remove redundant vertices from the original outline before
            // clipping any ears. Keep indices into Vertices unchanged.
            for (size_t i = 0; indices.size() > 3 && i < indices.size();)
            {
                const size_t previous = indices[(i + indices.size() - 1) % indices.size()];
                const size_t current = indices[i];
                const size_t next = indices[(i + 1) % indices.size()];
                const V incoming = Vertices[current] - Vertices[previous];
                const V outgoing = Vertices[next] - Vertices[current];
                if (incoming.Cross(outgoing) == 0 && incoming.Dot(outgoing) >= 0)
                {
                    indices.erase(indices.begin() + static_cast<std::ptrdiff_t>(i));
                    // Revisit the neighbours, including the closing edge.
                    i = 0;
                }
                else
                {
                    ++i;
                }
            }
            std::vector<IndexTriangle> triangles;
            triangles.reserve(indices.size() - 2);
            while (indices.size() > 3)
            {
                bool bRemoved = false;
                for (size_t i = 0; i < indices.size(); ++i)
                {
                    const size_t a = indices[(i + indices.size() - 1) % indices.size()], b = indices[i],
                                 c = indices[(i + 1) % indices.size()];
                    const T cross = (Vertices[b] - Vertices[a]).Cross(Vertices[c] - Vertices[a]);
                    if (cross == 0)
                    {
                        indices.erase(indices.begin() + static_cast<std::ptrdiff_t>(i));
                        bRemoved = true;
                        break;
                    }
                    if (cross < 0)
                    {
                        continue;
                    }
                    bool bOccupied = false;
                    for (size_t j : indices)
                    {
                        if (j != a && j != b && j != c)
                        {
                            const auto p = Vertices[j];
                            if ((Vertices[b] - Vertices[a]).Cross(p - Vertices[a]) >= 0 &&
                                (Vertices[c] - Vertices[b]).Cross(p - Vertices[b]) >= 0 &&
                                (Vertices[a] - Vertices[c]).Cross(p - Vertices[c]) >= 0)
                            {
                                bOccupied = true;
                                break;
                            }
                        }
                    }
                    if (!bOccupied)
                    {
                        triangles.push_back({a, b, c});
                        indices.erase(indices.begin() + static_cast<std::ptrdiff_t>(i));
                        bRemoved = true;
                        break;
                    }
                }
                if (!bRemoved)
                {
                    throw std::domain_error("Polygon triangulation failed");
                }
            }
            if ((Vertices[indices[1]] - Vertices[indices[0]]).Cross(Vertices[indices[2]] - Vertices[indices[0]]) > 0)
            {
                triangles.push_back({indices[0], indices[1], indices[2]});
            }
            return triangles;
        }

    private:
        void RequireValid() const
        {
            if (!IsValid())
            {
                throw std::domain_error("Invalid simple polygon");
            }
        }
    };

    template <std::floating_point T>
    struct TConvexHull2 : TPolygon2<T>
    {
        using V = TVector2<T>;
        using TPolygon2<T>::TPolygon2;
        bool IsValid() const { return this->IsConvex(); }
    };

    template <std::floating_point T>
    struct TConvexHull3
    {
        using V = TVector3<T>;
        using Face = std::array<size_t, 3>;
        std::vector<V> Vertices;
        std::vector<Face> Faces;
        bool IsValid() const
        {
            if (Vertices.size() < 4 || Faces.size() < 4)
            {
                return false;
            }
            for (const auto& face : Faces)
            {
                if (face[0] >= Vertices.size() || face[1] >= Vertices.size() || face[2] >= Vertices.size() ||
                    !Triangle(face).IsValid())
                {
                    return false;
                }
            }
            return true;
        }
        TTriangle3<T> Triangle(Face face) const
        {
            return {Vertices.at(face[0]), Vertices.at(face[1]), Vertices.at(face[2])};
        }
        TBounds3<T> GetBounds() const { return TBounds3<T>::FromPoints(Vertices); }
        bool Contains(V point, T tolerance = Math::Tolerance<T>) const
        {
            if (!IsValid() || !point.IsFinite())
            {
                return false;
            }
            for (const auto& face : Faces)
            {
                const auto triangle = Triangle(face);
                if (triangle.Normal().Dot(point - triangle.A) > tolerance)
                {
                    return false;
                }
            }
            return true;
        }
        V ClosestPoint(V point) const
        {
            if (!IsValid())
            {
                throw std::domain_error("Degenerate convex hull");
            }
            if (Contains(point))
            {
                return point;
            }
            V closest = Vertices.front();
            T best = closest.DistanceSquared(point);
            for (const auto& face : Faces)
            {
                const V candidate = Triangle(face).ClosestPoint(point);
                const T distance = candidate.DistanceSquared(point);
                if (distance < best)
                {
                    best = distance;
                    closest = candidate;
                }
            }
            return closest;
        }
        T Distance(V point) const { return point.Distance(ClosestPoint(point)); }
        T DistanceSquared(V point) const { return point.DistanceSquared(ClosestPoint(point)); }
    };

    using Polygon2F = TPolygon2<float32>;
    using Polygon2D = TPolygon2<float64>;
    using Polygon2 = Polygon2F;
    using ConvexHull2F = TConvexHull2<float32>;
    using ConvexHull2D = TConvexHull2<float64>;
    using ConvexHull2 = ConvexHull2F;
    using ConvexHull3F = TConvexHull3<float32>;
    using ConvexHull3D = TConvexHull3<float64>;
    using ConvexHull3 = ConvexHull3F;
} // namespace Loom

namespace Loom::Math
{
    template <std::floating_point T>
    TConvexHull2<T> ComputeConvexHull(std::span<const TVector2<T>> points)
    {
        using V = TVector2<T>;
        std::vector<V> sorted(points.begin(), points.end());
        for (const auto& p : sorted)
        {
            if (!p.IsFinite())
            {
                throw std::domain_error("Non-finite hull point");
            }
        }
        std::sort(sorted.begin(), sorted.end(),
                  [](const V& a, const V& b)
                  {
                      return a.X == b.X ? a.Y < b.Y : a.X < b.X;
                  });
        sorted.erase(std::unique(sorted.begin(), sorted.end()), sorted.end());
        if (sorted.size() <= 2)
        {
            return TConvexHull2<T>(std::move(sorted));
        }
        std::vector<V> hull;
        const auto append = [&](V point, size_t start)
        {
            while (hull.size() >= start + 2 && (hull.back() - hull[hull.size() - 2]).Cross(point - hull.back()) <= 0)
            {
                hull.pop_back();
            }
            hull.push_back(point);
        };
        for (V point : sorted)
        {
            append(point, 0);
        }
        const size_t lower = hull.size() - 1;
        for (size_t i = sorted.size() - 1; i-- > 0;)
        {
            append(sorted[i], lower);
        }
        hull.pop_back();
        return TConvexHull2<T>(std::move(hull));
    }

    template <std::floating_point T>
    TConvexHull3<T> ComputeConvexHull(std::span<const TVector3<T>> points,
                                      std::type_identity_t<T> tolerance = Tolerance<T>)
    {
        using V = TVector3<T>;
        using Face = typename TConvexHull3<T>::Face;
        if (!(tolerance >= 0) || !IsFinite(tolerance))
        {
            throw std::domain_error("Invalid hull tolerance");
        }
        TConvexHull3<T> result;
        std::vector<V> unique(points.begin(), points.end());
        for (const auto& p : unique)
        {
            if (!p.IsFinite())
            {
                throw std::domain_error("Non-finite hull point");
            }
        }
        std::sort(unique.begin(), unique.end(),
                  [](const V& a, const V& b)
                  {
                      return a.X != b.X ? a.X < b.X : a.Y != b.Y ? a.Y < b.Y : a.Z < b.Z;
                  });
        unique.erase(std::unique(unique.begin(), unique.end()), unique.end());
        const auto degenerate = [&]()
        {
            TConvexHull3<T> hull;
            hull.Vertices = std::move(unique);
            return hull;
        };
        if (unique.size() < 4)
        {
            return degenerate();
        }
        const auto& p = unique;
        size_t b = 0, c = 0, d = 0;
        T best = 0;
        for (size_t i = 1; i < p.size(); ++i)
        {
            const T distance = p[0].Distance(p[i]);
            if (distance > best)
            {
                best = distance;
                b = i;
            }
        }
        if (!(best > tolerance))
        {
            return degenerate();
        }
        const V axis = (p[b] - p[0]).Normalized();
        best = 0;
        for (size_t i = 1; i < p.size(); ++i)
        {
            if (i == b)
            {
                continue;
            }
            const T distance = (p[i] - p[0]).Cross(axis).Length();
            if (distance > best)
            {
                best = distance;
                c = i;
            }
        }
        if (!(best > tolerance))
        {
            return degenerate();
        }
        const V normal = axis.Cross((p[c] - p[0]).Normalized()).Normalized();
        best = 0;
        for (size_t i = 1; i < p.size(); ++i)
        {
            if (i == b || i == c)
            {
                continue;
            }
            const T distance = Abs(normal.Dot(p[i] - p[0]));
            if (distance > best)
            {
                best = distance;
                d = i;
            }
        }
        if (!(best > tolerance))
        {
            return degenerate();
        }
        const V interior = p[0] / 4 + p[b] / 4 + p[c] / 4 + p[d] / 4;
        const auto oriented = [&](Face face)
        {
            const V n = (p[face[1]] - p[face[0]]).Cross(p[face[2]] - p[face[0]]);
            if (n.Dot(interior - p[face[0]]) > 0)
            {
                std::swap(face[1], face[2]);
            }
            return face;
        };
        std::vector<Face> faces{oriented({0, b, c}), oriented({0, d, b}), oriented({0, c, d}), oriented({b, d, c})};
        for (size_t i = 0; i < p.size(); ++i)
        {
            if (i == 0 || i == b || i == c || i == d)
            {
                continue;
            }
            using Edge = std::array<size_t, 2>;
            std::vector<Edge> horizon;
            std::vector<Face> kept;
            for (const auto& face : faces)
            {
                const V n = (p[face[1]] - p[face[0]]).Cross(p[face[2]] - p[face[0]]).Normalized();
                if (n.Dot(p[i] - p[face[0]]) <= tolerance)
                {
                    kept.push_back(face);
                    continue;
                }
                for (size_t j = 0; j < 3; ++j)
                {
                    const Edge edge{face[j], face[(j + 1) % 3]};
                    const Edge reverse{edge[1], edge[0]};
                    const auto found = std::find(horizon.begin(), horizon.end(), reverse);
                    if (found == horizon.end())
                    {
                        horizon.push_back(edge);
                    }
                    else
                    {
                        horizon.erase(found);
                    }
                }
            }
            if (!horizon.empty())
            {
                for (const auto& edge : horizon)
                {
                    kept.push_back(oriented({edge[0], edge[1], i}));
                }
                faces = std::move(kept);
            }
        }
        std::vector<size_t> mapping(p.size(), p.size());
        for (auto face : faces)
        {
            for (auto& index : face)
            {
                if (mapping[index] == p.size())
                {
                    mapping[index] = result.Vertices.size();
                    result.Vertices.push_back(p[index]);
                }
                index = mapping[index];
            }
            result.Faces.push_back(face);
        }
        return result;
    }

    template <std::floating_point T>
    bool Intersects(const TSegment2<T>& segment, const TPolygon2<T>& polygon)
    {
        return polygon.Intersects(segment);
    }

    template <std::floating_point T>
    bool Raycast(const TRay2<T>& ray, const TPolygon2<T>& polygon, TRayHit2<T>& hit,
                 std::type_identity_t<T> maximum = std::numeric_limits<T>::infinity())
    {
        if (polygon.Vertices.size() < 3)
        {
            return false;
        }
        bool bHit = false;
        const bool bCounterClockwise = polygon.IsCounterClockwise();
        TRayHit2<T> result;
        for (size_t i = 0; i < polygon.Vertices.size(); ++i)
        {
            if (Raycast(ray, polygon.Edge(i), result, maximum))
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
    bool Raycast(const TRay2<T>& ray, const TConvexHull2<T>& hull, TRayHit2<T>& hit,
                 std::type_identity_t<T> maximum = std::numeric_limits<T>::infinity())
    {
        return Raycast(ray, static_cast<const TPolygon2<T>&>(hull), hit, maximum);
    }

    template <std::floating_point T>
    bool Raycast(const TRay3<T>& ray, const TConvexHull3<T>& hull, TRayHit3<T>& hit,
                 std::type_identity_t<T> maximum = std::numeric_limits<T>::infinity())
    {
        if (!hull.IsValid())
        {
            return false;
        }
        bool bHit = false;
        TRayHit3<T> result;
        for (const auto& face : hull.Faces)
        {
            if (Raycast(ray, hull.Triangle(face), result, maximum))
            {
                maximum = result.Distance;
                hit = result;
                bHit = true;
            }
        }
        return bHit;
    }
} // namespace Loom::Math
