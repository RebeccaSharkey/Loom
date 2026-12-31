// Each lane holds the same component of a different vector. The internal
// linkage here also prevents the linker sharing helpers across ISA boundaries.
namespace Loom::Math::Detail
{
    namespace
    {
        template <typename T>
        struct Packed
        {
            using P = Pack<T>;
            using V = typename P::V;
            using Input = Streams<const T>;
            using Output = Streams<T>;
            static constexpr size_t Width = sizeof(V) / sizeof(T);

            template <typename U>
            static Streams<U> Tail(Streams<U> s, size_t i)
            {
                return {s.X + i, s.Y + i, s.Z + i};
            }

            static void AddVectors(Input a, Input b, Output out, size_t count)
            {
                size_t i = 0;
                for (; count - i >= Width; i += Width)
                {
                    P::Store(out.X + i, P::Add(P::Load(a.X + i), P::Load(b.X + i)));
                    P::Store(out.Y + i, P::Add(P::Load(a.Y + i), P::Load(b.Y + i)));
                    P::Store(out.Z + i, P::Add(P::Load(a.Z + i), P::Load(b.Z + i)));
                }
                if (i < count)
                {
                    Scalar.Get<T>().Add(Tail(a, i), Tail(b, i), Tail(out, i), count - i);
                }
            }

            static void DotProducts(Input a, Input b, T* out, size_t count)
            {
                size_t i = 0;
                for (; count - i >= Width; i += Width)
                {
                    V sum = P::Mul(P::Load(a.X + i), P::Load(b.X + i));
                    sum = P::MultiplyAdd(P::Load(a.Y + i), P::Load(b.Y + i), sum);
                    P::Store(out + i, P::MultiplyAdd(P::Load(a.Z + i), P::Load(b.Z + i), sum));
                }
                if (i < count)
                {
                    Scalar.Get<T>().Dot(Tail(a, i), Tail(b, i), out + i, count - i);
                }
            }

            static void NormalizeVectors(Input a, Output out, size_t count)
            {
                const V one = P::Broadcast(1), zero = P::Broadcast(0);
                constexpr T inf = std::numeric_limits<T>::infinity();
                const V infinity = P::Broadcast(inf);
                size_t i = 0;
                for (; count - i >= Width; i += Width)
                {
                    V x = P::Load(a.X + i), y = P::Load(a.Y + i), z = P::Load(a.Z + i);
                    const V ax = P::Abs(x), ay = P::Abs(y), az = P::Abs(z);
                    V scale = P::Max(ax, P::Max(ay, az));
                    V valid = P::And(P::Greater(scale, zero), P::Greater(infinity, ax));
                    valid = P::And(valid, P::And(P::Greater(infinity, ay), P::Greater(infinity, az)));
                    scale = P::Select(valid, scale, one);
                    x = P::Div(P::And(valid, x), scale);
                    y = P::Div(P::And(valid, y), scale);
                    z = P::Div(P::And(valid, z), scale);
                    V squared = P::MultiplyAdd(z, z, P::MultiplyAdd(y, y, P::Mul(x, x)));
                    const V length = P::Sqrt(P::Select(valid, squared, one));
                    P::Store(out.X + i, P::Div(x, length));
                    P::Store(out.Y + i, P::Div(y, length));
                    P::Store(out.Z + i, P::Div(z, length));
                }
                if (i < count)
                {
                    Scalar.Get<T>().Normalize(Tail(a, i), Tail(out, i), count - i);
                }
            }

            template <bool bPoint>
            static void TransformVectors(const Coefficients<T>& m, Input a, Output out, size_t count)
            {
                size_t i = 0;
                for (; count - i >= Width; i += Width)
                {
                    const V x = P::Load(a.X + i), y = P::Load(a.Y + i), z = P::Load(a.Z + i);
                    const auto row = [&](const T* r)
                    {
                        V v = P::Mul(x, P::Broadcast(r[0]));
                        v = P::MultiplyAdd(y, P::Broadcast(r[1]), v);
                        v = P::MultiplyAdd(z, P::Broadcast(r[2]), v);
                        if constexpr (bPoint)
                        {
                            return P::Add(v, P::Broadcast(r[3]));
                        }
                        else
                        {
                            return v;
                        }
                    };
                    P::Store(out.X + i, row(m.Rows[0]));
                    P::Store(out.Y + i, row(m.Rows[1]));
                    P::Store(out.Z + i, row(m.Rows[2]));
                }
                if (i < count)
                {
                    auto fn = bPoint ? Scalar.Get<T>().Points : Scalar.Get<T>().Directions;
                    fn(m, Tail(a, i), Tail(out, i), count - i);
                }
            }
        };

        template <typename T>
        constexpr Kernels<T> Simd()
        {
            using K = Packed<T>;
            return {K::AddVectors, K::DotProducts, K::NormalizeVectors, K::template TransformVectors<false>,
                    K::template TransformVectors<true>};
        }
    } // namespace
} // namespace Loom::Math::Detail
