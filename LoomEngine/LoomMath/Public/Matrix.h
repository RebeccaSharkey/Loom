// © 2025 Ctrl Alt Delete Games. All rights reserved.

#pragma once

#include "Vector.h"
#include <array>

namespace Loom
{
    enum class ClipDepth
    {
        ZeroToOne,
        NegativeOneToOne
    };

    // Columns are contiguous. A * B applies B first.
    template <std::floating_point T, size_t N>
    struct TMatrix
    {
        static_assert(N >= 2 && N <= 4);
        using Column = TVector<T, N>;
        using Point = TVector<T, N == 4 ? 3 : 2>;

        std::array<Column, N> Columns{};

        constexpr TMatrix() : TMatrix(T(1)) {}
        constexpr explicit TMatrix(T diagonal)
        {
            for (size_t i = 0; i < N; ++i)
            {
                Columns[i][i] = diagonal;
            }
        }
        constexpr explicit TMatrix(std::array<Column, N> columns) : Columns(columns) {}

        template <typename U>
        constexpr explicit TMatrix(const TMatrix<U, N>& other)
        {
            for (size_t i = 0; i < N; ++i)
            {
                Columns[i] = Column(other[i]);
            }
        }

        static constexpr TMatrix Identity() { return TMatrix(); }
        static constexpr TMatrix Zero() { return TMatrix(T(0)); }
        constexpr Column& operator[](size_t col) { return Columns.at(col); }
        constexpr const Column& operator[](size_t col) const { return Columns.at(col); }
        constexpr T& operator()(size_t row, size_t col) { return (*this)[col][row]; }
        constexpr const T& operator()(size_t row, size_t col) const { return (*this)[col][row]; }
        constexpr bool operator==(const TMatrix&) const = default;
        constexpr bool NearlyEquals(const TMatrix& b, T tolerance = Math::Tolerance<T>) const
        {
            for (size_t i = 0; i < N; ++i)
            {
                if (!Columns[i].NearlyEquals(b[i], tolerance))
                {
                    return false;
                }
            }
            return true;
        }
        constexpr bool IsFinite() const
        {
            for (const auto& c : Columns)
            {
                if (!c.IsFinite())
                {
                    return false;
                }
            }
            return true;
        }

        constexpr TMatrix& operator+=(const TMatrix& b)
        {
            for (size_t i = 0; i < N; ++i)
            {
                Columns[i] += b[i];
            }
            return *this;
        }
        constexpr TMatrix& operator-=(const TMatrix& b)
        {
            for (size_t i = 0; i < N; ++i)
            {
                Columns[i] -= b[i];
            }
            return *this;
        }
        constexpr TMatrix& operator*=(T s)
        {
            for (auto& c : Columns)
            {
                c *= s;
            }
            return *this;
        }
        constexpr TMatrix& operator/=(T s)
        {
            for (auto& c : Columns)
            {
                c /= s;
            }
            return *this;
        }
        constexpr TMatrix operator+(const TMatrix& b) const { return TMatrix(*this) += b; }
        constexpr TMatrix operator-(const TMatrix& b) const { return TMatrix(*this) -= b; }
        constexpr TMatrix operator-() const { return *this * T(-1); }
        constexpr TMatrix operator*(T s) const { return TMatrix(*this) *= s; }
        constexpr TMatrix operator/(T s) const { return TMatrix(*this) /= s; }
        friend constexpr TMatrix operator*(T s, const TMatrix& m) { return m * s; }

        constexpr Column operator*(const Column& v) const
        {
            Column result = Columns[0] * v.X + Columns[1] * v.Y;
            if constexpr (N >= 3)
            {
                result += Columns[2] * v.Z;
            }
            if constexpr (N == 4)
            {
                result += Columns[3] * v.W;
            }
            return result;
        }
        constexpr TMatrix operator*(const TMatrix& b) const
        {
            TMatrix result = Zero();
            for (size_t i = 0; i < N; ++i)
            {
                result[i] = *this * b[i];
            }
            return result;
        }
        constexpr TMatrix& operator*=(const TMatrix& b) { return *this = *this * b; }

        constexpr TMatrix Transposed() const
        {
            TMatrix result = Zero();
            for (size_t i = 0; i < N; ++i)
            {
                for (size_t j = 0; j < N; ++j)
                {
                    result[i][j] = Columns[j][i];
                }
            }
            return result;
        }

        constexpr T Determinant() const
        {
            if constexpr (N == 2)
            {
                return Columns[0].Cross(Columns[1]);
            }
            else if constexpr (N == 3)
            {
                return Columns[0].Dot(Columns[1].Cross(Columns[2]));
            }
            else
            {
                T result = 0;
                for (size_t col = 0; col < N; ++col)
                {
                    TMatrix<T, 3> minor;
                    for (size_t i = 0, j = 0; i < N; ++i)
                    {
                        if (i != col)
                        {
                            minor[j++] = {Columns[i].Y, Columns[i].Z, Columns[i].W};
                        }
                    }
                    result += (col % 2 ? -1 : 1) * Columns[col].X * minor.Determinant();
                }
                return result;
            }
        }

        // Gauss-Jordan with partial pivoting. Compare each pivot to its original
        // column scale so uniformly small units are not mistaken for singularity.
        constexpr bool TryInverse(TMatrix& result, T tolerance = Math::Tolerance<T>) const
        {
            if (!IsFinite() || !Math::IsFinite(tolerance) || tolerance < 0)
            {
                return false;
            }
            TMatrix rows = Transposed(), inverse;
            bool bAffine = Columns[N - 1][N - 1] == 1;
            for (size_t i = 0; i < N - 1; ++i)
            {
                bAffine &= Columns[i][N - 1] == 0;
            }
            for (size_t i = 0; i < N; ++i)
            {
                size_t pivot = i;
                T scale = 0;
                for (size_t j = 0; j < N; ++j)
                {
                    scale = Math::Max(scale, Math::Abs(Columns[i][j]));
                    if (j > i && Math::Abs(rows[j][i]) > Math::Abs(rows[pivot][i]))
                    {
                        pivot = j;
                    }
                }
                // Translation does not affect invertibility of an affine map.
                if (bAffine && i == N - 1)
                {
                    scale = 1;
                }
                T divisor = rows[pivot][i];
                if (!Math::IsFinite(divisor) || Math::Abs(divisor) <= tolerance * scale)
                {
                    return false;
                }
                if (pivot != i)
                {
                    std::swap(rows[i], rows[pivot]);
                    std::swap(inverse[i], inverse[pivot]);
                }
                rows[i] /= divisor;
                inverse[i] /= divisor;
                for (size_t j = 0; j < N; ++j)
                {
                    if (i == j)
                    {
                        continue;
                    }
                    T factor = rows[j][i];
                    rows[j] -= rows[i] * factor;
                    inverse[j] -= inverse[i] * factor;
                }
            }
            if (!inverse.IsFinite() || !rows.IsFinite())
            {
                return false;
            }
            result = inverse.Transposed();
            return true;
        }

        constexpr TMatrix Inverse(T tolerance = Math::Tolerance<T>) const
        {
            TMatrix result;
            if (!TryInverse(result, tolerance))
            {
                throw std::domain_error("Non-invertible matrix");
            }
            return result;
        }

        static constexpr TMatrix Scaling(const Column& scale)
        {
            TMatrix result;
            for (size_t i = 0; i < N; ++i)
            {
                result[i][i] = scale[i];
            }
            return result;
        }
        static constexpr TMatrix Scaling(const Point& scale)
            requires(N >= 3)
        {
            return Scaling(Column(scale, 1));
        }
        static constexpr TMatrix Translation(const Point& offset)
            requires(N >= 3)
        {
            TMatrix result;
            result[N - 1] = Column(offset, 1);
            return result;
        }

        static TMatrix Rotation(T radians)
            requires(N == 2 || N == 3)
        {
            return PlaneRotation(0, 1, radians);
        }
        static TMatrix RotationX(T radians)
            requires(N >= 3)
        {
            return PlaneRotation(1, 2, radians);
        }
        static TMatrix RotationY(T radians)
            requires(N >= 3)
        {
            return PlaneRotation(2, 0, radians);
        }
        static TMatrix RotationZ(T radians)
            requires(N >= 3)
        {
            return PlaneRotation(0, 1, radians);
        }

        constexpr Point TransformPoint(const Point& v) const
            requires(N >= 3)
        {
            Column result = *this * Column(v, 1);
            return Point(result) / result[N - 1];
        }
        constexpr Point TransformDirection(const Point& v) const
            requires(N >= 3)
        {
            return Point(*this * Column(v, 0));
        }

        static TMatrix Compose2D(const Point& position, T angle, const Point& scale)
            requires(N == 3)
        {
            return Translation(position) * Rotation(angle) * Scaling(scale);
        }

        bool TryDecompose2D(Point& position, T& angle, Point& scale, T tolerance = Math::Tolerance<T>) const
            requires(N == 3)
        {
            if (!IsFinite() || !Math::IsFinite(tolerance) || tolerance < 0 || Columns[0].Z != 0 || Columns[1].Z != 0 ||
                Columns[2].Z != 1)
            {
                return false;
            }
            Point x(Columns[0]), y(Columns[1]);
            Point lengths(x.Length(), y.Length());
            if (!lengths.IsFinite() || !x.TryNormalize(x) || !y.TryNormalize(y) || Math::Abs(x.Dot(y)) > tolerance)
            {
                return false;
            }
            if (x.Cross(y) < 0)
            {
                lengths.Y = -lengths.Y;
            }
            angle = Math::Atan2(x.Y, x.X);
            scale = lengths;
            position = Point(Columns[2]);
            return true;
        }

        static TMatrix LookAt(const Point& eye, const Point& target, const Point& up = Point::Up())
            requires(N == 4)
        {
            Point z, x, vertical;
            if (!(eye - target).TryNormalize(z) || !up.TryNormalize(vertical) ||
                !vertical.Cross(z).TryNormalize(x, Math::Tolerance<T>))
            {
                throw std::domain_error("Degenerate view frame");
            }
            const Point y = z.Cross(x);
            return TMatrix({Column(x, -x.Dot(eye)), Column(y, -y.Dot(eye)), Column(z, -z.Dot(eye)), Column::Axis(3)})
                .Transposed();
        }

        static TMatrix Perspective(T verticalFov, T aspect, T nearPlane, T farPlane, ClipDepth depth)
            requires(N == 4)
        {
            if (!(verticalFov > 0 && verticalFov < Math::Pi<T> && aspect > 0 && nearPlane > 0 && farPlane > nearPlane &&
                  Math::IsFinite(aspect) && Math::IsFinite(farPlane)))
            {
                throw std::domain_error("Invalid perspective frustum");
            }
            TMatrix result = Zero();
            T tangent = Math::Tan(verticalFov / 2);
            if (!(tangent > 0))
            {
                throw std::domain_error("Perspective field of view out of range");
            }
            T f = 1 / tangent;
            T ratio = nearPlane / (farPlane - nearPlane);
            T range = depth == ClipDepth::ZeroToOne ? T(1) : T(2);
            result[0].X = f / aspect;
            result[1].Y = f;
            result[2].Z = -1 - range * ratio;
            result[2].W = -1;
            result[3].Z = -range * (nearPlane * (1 + ratio));
            if (!result.IsFinite())
            {
                throw std::domain_error("Perspective out of range");
            }
            return result;
        }

        static TMatrix Orthographic(T left, T right, T bottom, T top, T nearPlane, T farPlane, ClipDepth depth)
            requires(N == 4)
        {
            if (!(right > left && top > bottom && farPlane > nearPlane) || !Math::IsFinite(right - left) ||
                !Math::IsFinite(top - bottom) || !Math::IsFinite(farPlane - nearPlane))
            {
                throw std::domain_error("Invalid orthographic volume");
            }
            TMatrix result;
            T range = depth == ClipDepth::ZeroToOne ? 1 : 2;
            result[0].X = 2 / (right - left);
            result[1].Y = 2 / (top - bottom);
            result[2].Z = -range / (farPlane - nearPlane);
            result[3] = {-1 - left * result[0].X, -1 - bottom * result[1].Y, 1 - range + nearPlane * result[2].Z, 1};
            if (!result.IsFinite())
            {
                throw std::domain_error("Orthographic volume out of range");
            }
            return result;
        }

    private:
        static TMatrix PlaneRotation(size_t x, size_t y, T angle)
        {
            TMatrix result;
            result[x][x] = result[y][y] = Math::Cos(angle);
            result[x][y] = Math::Sin(angle);
            result[y][x] = -result[x][y];
            return result;
        }
    };

    template <typename T>
    using TMatrix2 = TMatrix<T, 2>;
    using Matrix2F = TMatrix2<float32>;
    using Matrix2D = TMatrix2<float64>;
    using Matrix2 = Matrix2F;

    template <typename T>
    using TMatrix3 = TMatrix<T, 3>;
    using Matrix3F = TMatrix3<float32>;
    using Matrix3D = TMatrix3<float64>;
    using Matrix3 = Matrix3F;

    template <typename T>
    using TMatrix4 = TMatrix<T, 4>;
    using Matrix4F = TMatrix4<float32>;
    using Matrix4D = TMatrix4<float64>;
    using Matrix4 = Matrix4F;
} // namespace Loom

namespace Loom::Math
{
    template <typename M>
    constexpr auto Identity() -> decltype(M::Identity())
    {
        return M::Identity();
    }

    template <std::floating_point T, size_t N>
    constexpr bool IsFinite(const TMatrix<T, N>& m)
    {
        return m.IsFinite();
    }

    template <std::floating_point T, size_t N>
    constexpr bool NearlyEqual(const TMatrix<T, N>& a, const TMatrix<T, N>& b,
                               std::type_identity_t<T> tolerance = Tolerance<T>)
    {
        return a.NearlyEquals(b, tolerance);
    }

    template <std::floating_point T, size_t N>
    constexpr auto Transpose(const TMatrix<T, N>& m)
    {
        return m.Transposed();
    }

    template <std::floating_point T, size_t N>
    constexpr T Determinant(const TMatrix<T, N>& m)
    {
        return m.Determinant();
    }

    template <std::floating_point T, size_t N>
    constexpr auto Inverse(const TMatrix<T, N>& m, std::type_identity_t<T> tolerance = Tolerance<T>)
    {
        return m.Inverse(tolerance);
    }

    template <std::floating_point T, size_t N>
    constexpr bool TryInverse(const TMatrix<T, N>& m, TMatrix<T, N>& result,
                              std::type_identity_t<T> tolerance = Tolerance<T>)
    {
        return m.TryInverse(result, tolerance);
    }

    template <std::floating_point T, size_t N>
    constexpr auto TransformPoint(const TMatrix<T, N>& m, const typename TMatrix<T, N>::Point& point)
        requires(N >= 3)
    {
        return m.TransformPoint(point);
    }

    template <std::floating_point T, size_t N>
    constexpr auto TransformDirection(const TMatrix<T, N>& m, const typename TMatrix<T, N>::Point& direction)
        requires(N >= 3)
    {
        return m.TransformDirection(direction);
    }

    // Spatial builders default to homogeneous matrices, so translation, rotation
    // and scale can be multiplied together. Specify N for a linear matrix.
    template <std::floating_point T, size_t N>
    constexpr auto Translation(const TVector<T, N>& offset)
        requires(N == 2 || N == 3)
    {
        return TMatrix<T, N + 1>::Translation(offset);
    }

    template <size_t N = 3, std::floating_point T>
    constexpr auto Scaling(const TVector2<T>& scale)
        requires(N == 2 || N == 3)
    {
        return TMatrix<T, N>::Scaling(scale);
    }

    template <size_t N = 4, std::floating_point T>
    constexpr auto Scaling(const TVector3<T>& scale)
        requires(N == 3 || N == 4)
    {
        return TMatrix<T, N>::Scaling(scale);
    }

    template <size_t N = 4, std::floating_point T>
    constexpr auto Scaling(const TVector4<T>& scale)
        requires(N == 4)
    {
        return TMatrix4<T>::Scaling(scale);
    }

    template <size_t N = 3, std::floating_point T>
    auto Rotation(T radians)
        requires(N == 2 || N == 3)
    {
        return TMatrix<T, N>::Rotation(radians);
    }

    template <size_t N = 4, std::floating_point T>
    auto RotationX(T radians)
        requires(N == 3 || N == 4)
    {
        return TMatrix<T, N>::RotationX(radians);
    }

    template <size_t N = 4, std::floating_point T>
    auto RotationY(T radians)
        requires(N == 3 || N == 4)
    {
        return TMatrix<T, N>::RotationY(radians);
    }

    template <size_t N = 4, std::floating_point T>
    auto RotationZ(T radians)
        requires(N == 3 || N == 4)
    {
        return TMatrix<T, N>::RotationZ(radians);
    }

    template <std::floating_point T>
    auto Compose2D(const TVector2<T>& position, std::type_identity_t<T> angle, const TVector2<T>& scale)
    {
        return TMatrix3<T>::Compose2D(position, angle, scale);
    }

    template <std::floating_point T>
    bool TryDecompose2D(const TMatrix3<T>& m, TVector2<T>& position, T& angle, TVector2<T>& scale,
                        std::type_identity_t<T> tolerance = Tolerance<T>)
    {
        return m.TryDecompose2D(position, angle, scale, tolerance);
    }

    template <std::floating_point T>
    auto LookAt(const TVector3<T>& eye, const TVector3<T>& target, const TVector3<T>& up = TVector3<T>::Up())
    {
        return TMatrix4<T>::LookAt(eye, target, up);
    }

    template <std::floating_point T>
    auto Perspective(T verticalFov, std::type_identity_t<T> aspect, std::type_identity_t<T> nearPlane,
                     std::type_identity_t<T> farPlane, ClipDepth depth)
    {
        return TMatrix4<T>::Perspective(verticalFov, aspect, nearPlane, farPlane, depth);
    }

    template <std::floating_point T>
    auto Orthographic(T left, std::type_identity_t<T> right, std::type_identity_t<T> bottom,
                      std::type_identity_t<T> top, std::type_identity_t<T> nearPlane, std::type_identity_t<T> farPlane,
                      ClipDepth depth)
    {
        return TMatrix4<T>::Orthographic(left, right, bottom, top, nearPlane, farPlane, depth);
    }
} // namespace Loom::Math
