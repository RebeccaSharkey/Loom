// © 2025 Ctrl Alt Delete Games. All rights reserved.

#include "Batch.h"
#include "SIMD/Kernels.h"

namespace Loom::Math::Batch
{
    namespace
    {
        template <typename T>
        Detail::Streams<T> Checked(Vector3Batch<T> view, size_t count)
        {
            if (view.X.size() != count || view.Y.size() != count || view.Z.size() != count)
            {
                throw std::invalid_argument("Mismatched batch lengths");
            }
            return {view.X.data(), view.Y.data(), view.Z.data()};
        }

        template <typename T, size_t N>
        Detail::Coefficients<T> Rows(const TMatrix<T, N>& m)
        {
            Detail::Coefficients<T> result{};
            for (size_t i = 0; i < 3; ++i)
            {
                for (size_t j = 0; j < N; ++j)
                {
                    result.Rows[i][j] = m(i, j);
                }
            }
            return result;
        }
    } // namespace

    template <typename T>
    void Add(Vector3Batch<const T> a, Vector3Batch<const T> b, Vector3Batch<T> output)
    {
        size_t n = output.X.size();
        Detail::Selected(n).Get<T>().Add(Checked(a, n), Checked(b, n), Checked(output, n), n);
    }

    template <typename T>
    void Dot(Vector3Batch<const T> a, Vector3Batch<const T> b, std::span<T> output)
    {
        size_t n = output.size();
        Detail::Selected(n).Get<T>().Dot(Checked(a, n), Checked(b, n), output.data(), n);
    }

    template <typename T>
    void Normalize(Vector3Batch<const T> input, Vector3Batch<T> output)
    {
        size_t n = output.X.size();
        Detail::Selected(n).Get<T>().Normalize(Checked(input, n), Checked(output, n), n);
    }

    template <typename T>
    void TransformDirections(const TMatrix3<T>& m, Vector3Batch<const T> input, Vector3Batch<T> output)
    {
        size_t n = output.X.size();
        Detail::Selected(n).Get<T>().Directions(Rows(m), Checked(input, n), Checked(output, n), n);
    }

    template <typename T>
    void TransformPoints(const TMatrix4<T>& m, Vector3Batch<const T> input, Vector3Batch<T> output)
    {
        if (m[0].W != 0 || m[1].W != 0 || m[2].W != 0 || m[3].W != 1)
        {
            throw std::invalid_argument("Batch points require an affine matrix");
        }
        size_t n = output.X.size();
        Detail::Selected(n).Get<T>().Points(Rows(m), Checked(input, n), Checked(output, n), n);
    }

    template void Add(Vector3Batch<const float32>, Vector3Batch<const float32>, Vector3Batch<float32>);
    template void Dot(Vector3Batch<const float32>, Vector3Batch<const float32>, std::span<float32>);
    template void Normalize(Vector3Batch<const float32>, Vector3Batch<float32>);
    template void TransformDirections(const TMatrix3<float32>&, Vector3Batch<const float32>, Vector3Batch<float32>);
    template void TransformPoints(const TMatrix4<float32>&, Vector3Batch<const float32>, Vector3Batch<float32>);

    template void Add(Vector3Batch<const float64>, Vector3Batch<const float64>, Vector3Batch<float64>);
    template void Dot(Vector3Batch<const float64>, Vector3Batch<const float64>, std::span<float64>);
    template void Normalize(Vector3Batch<const float64>, Vector3Batch<float64>);
    template void TransformDirections(const TMatrix3<float64>&, Vector3Batch<const float64>, Vector3Batch<float64>);
    template void TransformPoints(const TMatrix4<float64>&, Vector3Batch<const float64>, Vector3Batch<float64>);
} // namespace Loom::Math::Batch
