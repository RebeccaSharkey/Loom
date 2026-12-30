# Native mathematics

Every Loom project includes `LoomMath`. Include `Math/Math.h` or `LoomEngine.h`
and call functions such as `Loom::Math::Dot(a, b)`. No descriptor changes are
needed. A standalone CMake target can link `Loom::Math` directly.

The value types and scalar functions are defined in the installed headers.
Batch functions link from the LoomMath static library.

For individual types, include `Math/Vector.h`, `Math/Matrix.h`,
`Math/Quaternion.h` or `Math/Transform.h` directly. Scalar utilities and
batch operations are available in `Math/Scalar.h` and `Math/Batch.h`.

```cpp
#include "Math/Math.h"

using namespace Loom;

Vector3 position(10, 5, 0);
const Vector3 velocity(2, 0, 0);
position += velocity * 0.5f;
float32 speed = Math::Length(velocity);
float32 horizontalSpeed = Loom::Math::Dot(velocity, Vector3::Right());
Vector3 direction = Math::Normalize(velocity);
Vector3 normal = Math::Cross(direction, Vector3::Up());
float32 distance = Math::Distance(position, Vector3::Zero());

auto model = Math::Compose2D(Vector2(20, 10), Math::Radians(90.f), Vector2(2, 2));
Vector2 corner = Math::TransformPoint(model, {1, 0});  // (20, 12)

TransformD camera({1e9, 5, 10}, Math::FromEuler(Vector3D(0, 0.25, 0)));
Vector3D world = Math::TransformPoint(camera, {0, 0, -2});
Vector3D local = Math::InverseTransformPoint(camera, world);
```

## Types and storage

| Single precision (default) | Double precision | Integer | Number of scalars |
|---|---|---|---|
| Vector2, Vector2F | Vector2D | IntVector2 | 2 |
| Vector3, Vector3F | Vector3D | IntVector3 | 3 |
| Vector4, Vector4F | Vector4D | IntVector4 | 4 |
| Matrix2, Matrix2F | Matrix2D | | 4 |
| Matrix3, Matrix3F | Matrix3D | | 9 |
| Matrix4, Matrix4F | Matrix4D | | 16 |
| Quaternion, QuaternionF | QuaternionD | | 4 |
| Transform, TransformF | TransformD | | 10 |

Templates include `TVector3<T>`, `TMatrix4<T>`, `TQuaternion<T>` and `TTransform<T>`.
The uppercase suffixes `F` and `D` select `float32` and `float64` respectively.
Use explicit conversions such as `Vector3D(position)`. Use double precision
for large world coordinates and subtract the camera origin before narrowing.

The value types are standard-layout, trivially copyable and aligned to their
scalar type. A Vector3 occupies 12 bytes.
Use the named fields or checked indices. Separate data members do not form a
C++ array. Use explicit packing for file byte order, shader layout rules or GPU
buffers with different alignment. The constructors, fields, instance methods
and operators can be bound as userdata later. Loom includes no Lua runtime here.

## Conventions

- The world is right-handed. Right is +X, up is +Y and forward is −Z.
  X cross Y gives +Z. In the XY plane positive rotation is counterclockwise.
- Angles use radians. Euler components are rotations about fixed X, then Y,
  then Z, equivalent to `Rz * Ry * Rx`. At gimbal lock `ToEuler` sets X to zero.
  Equivalent Euler triples and quaternion signs can differ after a round trip.
- Matrix columns are stored in order in `Columns`. Use `m[column][row]` or
  `m(row, column)`. Column vectors multiply on the right. `A * B * p` applies
  B before A. Translation is in the final column. TRS means `T * R * S`.
- View space looks down −Z. `Matrix4::LookAt(eye, target, up)` builds a world-to-view
  matrix. Pass a vertical field of view and width/height aspect to
  `Perspective(fov, aspect, near, far, depth)`. Distances satisfy 0 < near < far.
  `Orthographic(left, right, bottom, top, near, far, depth)` accepts ordered
  bounds and signed plane distances.
- Choose `ClipDepth::ZeroToOne` or `ClipDepth::NegativeOneToOne` explicitly.
  After dividing by W the near plane maps to 0 or −1 and the far plane to +1.
  Normalised X and Y span [−1, 1] with +Y up. For top-left screen coordinates,
  use `((x + 1) * width / 2, (1 - y) * height / 2)` in continuous pixel units.
  The maths library performs no viewport flip, clipping or pixel rounding.

## API guide

### Calling conventions

Use `Loom::Math` for individual values. Functions take the object first and
forward to the corresponding member, preserving its precision, tolerances and
failure behaviour. The member API remains available. For example,
`Math::Distance(a, b)` and `a.Distance(b)` compute the same result.

| Namespace call | Member or factory |
|---|---|
| `Math::Normalize(v)` | `v.Normalized()` |
| `Math::TryNormalize(v, out, minimumLength)` | `v.TryNormalize(out, minimumLength)` |
| `Math::NearlyEqual(a, b, tolerance)` | `a.NearlyEquals(b, tolerance)` for vectors and matrices |
| `Math::Transpose(m)` | `m.Transposed()` |
| `Math::TryInverse(m, out)` | `m.TryInverse(out)` |
| `Math::Slerp(a, b, t)` | `Quaternion::Slerp(a, b, t)` |
| `Math::TryCompose(parent, child, out)` | `parent.TryCompose(child, out)` |
| `Math::Identity<Matrix4>()`, `Math::Up<Vector3>()` | `Matrix4::Identity()`, `Vector3::Up()` |

`Normalize` returns a copy. A zero vector yields zero, while a zero quaternion
has no rotation and throws. Use `TryNormalize` to check either case. Integer
vector geometry returns double precision, including the output of `TryNormalize`.
Matching operands must have the same type. Pass typed values such as
`Vector3(1, 2, 3)` when template deduction needs the dimension or precision.

Matrix builders default to homogeneous coordinates. For 2D, `Math::Rotation(angle)`,
`Math::Translation(offset2)` and `Math::Scaling(scale2)` produce Matrix3 values.
For 3D, `Math::RotationX/Y/Z(angle)`, `Math::Translation(offset3)` and
`Math::Scaling(scale3)` produce Matrix4 values. Specify the dimension for linear
matrices, for example `Math::Rotation<2>(angle)` or `Math::Scaling<3>(scale3)`.
Use floating-point angles and bounds to select precision. For projection matrices,
the first argument determines precision.

### Scalars

`Loom::Math` exposes `Pi<T>`, `TwoPi<T>`, `HalfPi<T>`, `E<T>`, `Epsilon<T>`
and `Tolerance<T>`. Match argument types, for example `Math::Lerp(1.f, 2.f, 0.5f)`.

| Functions | Behaviour |
|---|---|
| Abs, Min, Max, Clamp, Saturate | Use ordered clamp bounds. Saturate clamps to [0, 1]. |
| Lerp, InverseLerp, Remap, SmoothStep | Interpolation extrapolates. SmoothStep clamps the parameter. Equal source endpoints give parameter zero. Remap takes value, source endpoints, destination endpoints. |
| Round, Floor, Ceil | Floating-point result. Halfway cases round away from zero with Round. |
| Sin, Cos, Tan, Asin, Acos, Atan, Atan2 | Standard library semantics. Atan2 takes Y then X. |
| Degrees, Radians, WrapDegrees, WrapRadians | Convert to the named unit or wrap to [−180, 180) or [−π, π). |
| Sqrt, ReciprocalSqrt, Pow, Exp, Log, Log2, Log10 | Log is natural. ReciprocalSqrt uses a square root and division, returning positive infinity at zero. |
| IsFinite, IsInfinity, IsNaN, NearlyEqual | Classification and combined absolute/relative comparison. |

### Vectors

- Default construction gives zero. Construct from components, a repeated
  scalar, or a shorter vector plus its final component. Explicit conversion
  from a longer vector discards trailing components. Access `X, Y, Z, W` as
  appropriate, or use `v[i]`.
- `Zero()`, `One()`, `Axis(i)`, `Right()`, `Left()`, `Up()`, `Down()`,
  `Forward()` and `Backward()` are constexpr factories. Z directions need at
  least three components. Four-dimensional direction factories have W = 0.
- Unary minus, component-wise and scalar arithmetic, compound assignments,
  exact equality, `NearlyEquals`, `IsFinite`, `Abs`, `Clamp`, static `Min` and
  `Max` work across dimensions.
- Use `Loom::Math::Dot(a, b)` or `a.Dot(b)` for a single pair of matching
  vectors or quaternions. Both forms support compile-time evaluation.
- Use `Length`, `LengthSquared`, `Distance`, `DistanceSquared`, `Angle`
  and `Cross`. The 2D cross product is a signed scalar. The 3D result is a vector.
- `TryNormalize(out, minimumLength)` requires a finite length above the chosen
  threshold (default zero). `Normalized` returns zero on failure. Normalisation
  scales by the largest absolute component before squaring, even when the true
  length would overflow. Zero or invalid directions give zero for `Angle`.
- `Project(axis)`, `Reject(axis)` and `Reflect(normal)` accept unnormalised axes.
  A zero axis gives zero projection and leaves rejection and reflection unchanged.
  `Refract(normal, eta)` normalises both inputs. Point the normal against the
  incident ray. Use incident/transmitted refractive index for eta. Invalid inputs
  or total internal reflection return zero.
- `Vector3::Lerp(a, b, t)` interpolates components. `v.MoveTowards(target, step)`
  stops at the target and ignores nonpositive steps.
- Integer vector arithmetic uses int64 intermediates and saturates to int32.
  Integer Abs saturates the most negative value. Explicit floating vector to
  integer conversion truncates toward zero, clamps overflow and maps NaN to zero.
  Geometry including dot, cross, distances and interpolation uses float64 for
  integer vectors. Large integer products can lose low bits in float64.

### Matrices, quaternions and transforms

Matrices default to `Identity()`. Use `Zero()`, a scalar diagonal or an array
of columns. Arithmetic supports addition, subtraction, negation, scalar
multiplication/division, matrix products, compound assignments and matrix-vector
products. Also available are `Transposed`, `Determinant`, `TryInverse`, `Inverse`,
`IsFinite`, exact equality and `NearlyEquals`.

`Scaling` accepts full diagonal or homogeneous spatial scale. `Rotation` works
on the XY plane for Matrix2 and Matrix3. Matrix3 and Matrix4 support
`RotationX/Y/Z`. In homogeneous 2D and 3D use `Translation`, `TransformPoint`
(W = 1, divides by resulting W) and `TransformDirection` (W = 0, drops resulting W).
Use full vector multiplication to retain clip W. For surface normals under
non-uniform scale, use the inverse transpose of the linear part and normalise.

Quaternions store `X, Y, Z, W` with scalar W and default to `Identity()`. Products
use Hamilton order. Use `VectorPart`, addition/subtraction, negation, scalar
multiplication/division, compound assignments, `Length`, `LengthSquared`, `Dot`,
`Conjugate`, `Inverse`, `TryNormalize`, `Normalized`, `IsFinite` and `SameRotation`.
Equality compares components. SameRotation compares unit quaternions up to sign.

- `FromAxisAngle`, `ToAxisAngle`, `FromEuler`, `ToEuler`, `ToMatrix`,
  `TryFromMatrix` and `FromMatrix` convert rotations. The matrix must be an
  orthonormal Matrix3 with positive determinant. Axis-angle output uses [0, π]
  with +X for identity. `Rotate(v)` and rotation conversions normalise their input.
- `Between(a, b)` gives the shortest rotation. Opposite directions use a
  deterministic perpendicular axis. Directions within the default tolerance
  of parallel or antiparallel use the limiting rotation.
- `Lerp` linearly interpolates raw components. Opposite signs can cancel.
  `Nlerp` and `Slerp` normalise, choose the shorter arc and return unit results
  for t in [0, 1]. Slerp switches to normalised linear interpolation when
  1 − |dot| is at most the tolerance.

`Transform` stores `Position`, `Rotation` and `Scale`. It defaults to identity.
Point and direction methods include scale. `InverseTransformPoint` and
`InverseTransformDirection` undo the operations in reverse order. `ToMatrix`,
`parent.ToWorldSpace(local)` and `parent.ToLocalSpace(world)` return Matrix4.

**Shear requires a matrix.** A non-uniform parent scale followed in the
hierarchy by a rotated child may produce non-orthogonal basis columns.
The inverse of a rotated non-uniform scale can also contain shear.

```cpp
Transform parent({}, Quaternion{}, {2, 1, 1});
Transform child({}, Quaternion::FromEuler({0, 0, Math::Pi<float32> / 4}));
Matrix4 exact = parent.ToWorldSpace(child);
Transform combined;
bool fits = parent.TryCompose(child, combined);  // false, keep exact
```

`Transform::TryFromMatrix`, `TryCompose`, `TryInverse` and
`Matrix3::TryDecompose2D(position, angle, scale)` reject projective matrices,
zero-length axes and shear beyond the normalised orthogonality tolerance.
The affine last row must be exact. A reflection is assigned to X scale in 3D
or Y scale in 2D. Scale signs and rotations are not uniquely recoverable.
Use `Transform::ToMatrix` and `Matrix3::Compose2D` to reconstruct the map.

## Numerical contract

- Use standard floating-point semantics with gradual underflow and normal
  rounding. Fast-math and flush-to-zero modes can change classification,
  subnormal behaviour and rounding. Basic operations can overflow or underflow.
  Check `IsFinite` at input boundaries. Ordinary arithmetic and standard library
  domain errors follow platform floating-point behaviour. Explicit conversion
  from double to float maps out-of-range magnitudes to signed infinity.
- `NearlyEqual(a, b, absolute, relative)` accepts exact equality or finite values
  with `abs(a - b) <= max(absolute, relative * max(abs(a), abs(b)))`. NaNs
  never compare equal. Both defaults are 16 machine epsilons, about 1.91e−6
  for float32 and 3.55e−15 for float64. Use an application-specific absolute
  tolerance with relative tolerance zero for a fixed physical error budget.
- Checked `Try` operations return false and leave outputs unchanged on failure.
  Index errors throw `std::out_of_range`. Zero divisors in vector, matrix and
  quaternion operators (including zero projection W or inverse scale) throw
  `std::domain_error`. The same applies to failed `Inverse`, invalid view frames
  and projection parameters, zero/non-finite rotation quaternions, invalid axes
  and failed throwing matrix-to-quaternion conversions. Use `TryNormalize` for
  a fallible quaternion normalisation. Zero scale is valid for forward mapping.
- Inversion uses partial pivoting. It rejects non-finite results and pivots
  no larger than tolerance times their original column magnitude. The final
  affine pivot uses unit scale so a large translation alone does not cause
  rejection. Conditioning still limits accuracy. Determinants, products and
  unscaled squared lengths require representable intermediates. Use double
  precision and check residuals for demanding inputs.

## Batch processing

Use borrowed structure-of-arrays views when a system already stores its
components separately. Compact vectors never require SIMD padding or long
loads across adjacent objects. For isolated operations use the inline types.

```cpp
float32 x[8]{1, 2, 3}, y[8]{}, z[8]{}, ox[8], oy[8], oz[8];
Vector3Batch<const float32> input{x, y, z};
Vector3Batch<float32> output{ox, oy, oz};
Math::Batch::Normalize(input, output);
```

`Math::Batch` provides `Add(a,b,out)`, `Dot(a,b,scalarSpan)`, `Normalize(in,out)`,
`TransformDirections(matrix3,in,out)` and `TransformPoints(matrix4,in,out)`.
All spans must have equal lengths. **Output spans must be disjoint from each
other and from inputs.** Inputs may be shared. Empty batches are valid.
Length mismatches and non-affine point matrices throw `std::invalid_argument`.
No hidden allocation or layout conversion occurs. Use float32 or float64.

For fewer than eight elements, Loom uses portable loops. Larger batches on
x64 use AVX when the CPU and OS support it. Otherwise Loom uses a mix of
portable loops and SSE2 on x64. Configure with `-DLOOM_MATH_SIMD=OFF` to use
portable loops for all batches.
