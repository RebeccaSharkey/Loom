// © 2025 Ctrl Alt Delete Games. All rights reserved.

#pragma once

#include "Matrix.h"
#include <span>

namespace Loom
{
    // Borrowed structure-of-arrays view. All components must have the same size.
    template <typename T>
    struct Vector3Batch
    {
        static_assert(std::same_as<std::remove_const_t<T>, float32> || std::same_as<std::remove_const_t<T>, float64>);
        std::span<T> X, Y, Z;
    };

    namespace Math::Batch
    {
        // Each output stream must be disjoint from every other stream.
        template <typename T>
        void Add(Vector3Batch<const T> a, Vector3Batch<const T> b, Vector3Batch<T> output);

        template <typename T>
        void Dot(Vector3Batch<const T> a, Vector3Batch<const T> b, std::span<T> output);

        template <typename T>
        void Normalize(Vector3Batch<const T> input, Vector3Batch<T> output);

        template <typename T>
        void TransformDirections(const TMatrix3<T>& matrix, Vector3Batch<const T> input, Vector3Batch<T> output);

        template <typename T>
        void TransformPoints(const TMatrix4<T>& affine, Vector3Batch<const T> input, Vector3Batch<T> output);
    } // namespace Math::Batch
} // namespace Loom
