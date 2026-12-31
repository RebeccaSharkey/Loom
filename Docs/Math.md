# Native mathematics

Every Loom project includes `LoomMath`. Include `LoomMath.h` or `LoomEngine.h`
and call functions such as `Loom::Math::Dot(a, b)`. No descriptor changes are
needed. A standalone CMake target can link `Loom::Math` directly.

The value types and scalar functions are defined in the installed headers.
Batch functions link from the LoomMath static library.

For individual types, include `Vector.h`, `Matrix.h`, `Quaternion.h`,
`Transform.h`, `Rect.h`, `Colour.h`, `Geometry.h`, `Intersection.h`,
`Polygon.h`, `Spline.h` or `Projection.h` directly. Scalar utilities and
batch operations are available in `Scalar.h` and `Batch.h`.

```cpp
#include "LoomMath.h"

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

Transform3D camera({1e9, 5, 10}, Math::FromEuler(Vector3D(0, 0.25, 0)));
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
| Transform2, Transform2F | Transform2D | | 5 |
| Transform, Transform3, Transform3F | Transform3D | | 10 |
| Rect, RectF | RectD | IntRect | 4 |
| Bounds2, Bounds2F | Bounds2D | | 4 |
| Bounds3, Bounds3F | Bounds3D | | 6 |

Templates include `TVector3<T>`, `TMatrix4<T>`, `TQuaternion<T>`, `TTransform2<T>` and `TTransform3<T>`.
The uppercase suffixes `F` and `D` select `float32` and `float64` respectively.
Use explicit conversions such as `Vector3D(position)`. Use double precision
for large world coordinates and subtract the camera origin before narrowing.

The compact vector, matrix, quaternion and transform value types are standard-layout, trivially copyable and aligned to their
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
  The viewport helpers perform this conversion explicitly. They do not clip or round pixels.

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

`Transform3` stores `Position`, quaternion `Rotation` and `Scale`. It defaults to identity.
`Transform` is an alias for `Transform3`. `Transform2` provides the same operation set
with two-dimensional position and scale, a scalar angle in radians, and Matrix3 results.
The explicit precision names formerly called `TransformF` and `TransformD`
are now `Transform3F` and `Transform3D`. The template is `TTransform3<T>`.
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

### Additional scalar and vector utilities

Use `Math::Sign`, `Fract`, `Mod`, `MoveTowards`, `DeltaAngle`, `LerpAngle`,
`MoveTowardsAngle`, `PingPong`, `Snap` and `SmootherStep`. Modulo requires a
positive modulus and returns a nonnegative remainder. Angle helpers use radians
and wrap to [-pi, pi). Movement steps must be positive to make progress.

Vectors support `Perpendicular` (positive 90-degree rotation in 2D and a
deterministic perpendicular in 3D), `PerpendicularClockwise` (2D),
`OrthonormalBasis` (3D, returns false for an invalid direction), `SignedAngle`
(2D), `Rotated` (2D), `FromAngle` (2D), `Heading`, `ClampMagnitude`,
`IsNearlyZero`, `IsNormalized`, `IsParallel`, `IsPerpendicular`,
`Floor`, `Round`, `Ceil` and `Snap`. `Slide(normal)` is an alias for
the existing `Reject(normal)`.

```cpp
Vector2 rawInput(0.55f, 0);
Vector2 movement = Math::ApplyRadialDeadzone(rawInput, 0.15f, 0.95f);
Vector2 slide = Math::Slide(Vector2(2, -1), Vector2::Up());
Vector2 perpendicular = Math::Perpendicular(Vector2::Right());
```

Radial deadzones preserve the input direction, map magnitudes at or below the
inner threshold to zero and at or above the outer threshold to one. Axial
deadzones remap each component independently. Thresholds must be finite,
with a nonnegative inner threshold strictly below the outer threshold.
The outer threshold defaults to one and may exceed one. Input-device
normalization and settings belong to the input system.
Non-finite radial input returns zero; axial remapping maps a non-finite
component to zero.

### Rectangles and colours

```cpp
Rect button({20, 30}, {100, 40});
bool bInside = button.Contains(Vector2(119, 69));
Rect clip = button.Intersection(Rect({40, 40}, {100, 30}));
IntRect atlasRegion({0, 0}, {64, 64});
Colour tint = Colour::FromHex(0xFF8040FF).WithAlpha(0.8f);
Colour32 encoded = tint.ToSRGB();
```

`Rect` uses top-left position, downward-positive Y and size. Left/top are
inclusive and right/bottom exclusive for point containment. Touching rectangles
do not overlap. Negative sizes are invalid until `Normalized()` is called or
the rectangle is rebuilt using `FromPoints()`. Zero size on either axis is
valid and empty. Use `Left`, `Right`, `Top`, `Bottom`, the four named corners,
`Centre`, `Contains`, `Overlaps`, `Expanded`, `Translated`, `Area`,
`Intersection`, `Union`, `ClosestPoint`, `Distance` and `DistanceSquared`.
Closest point and distance use the closed geometric boundary. Negative expansion
shrinks at most to zero size. Integer rectangles use widened edge and area
arithmetic, floating-point centres/corners, and reject unrepresentable results
of rectangle-producing operations. `FromCentre` is available for floating rectangles.

`Colour` stores float32 linear RGBA with straight alpha and defaults to white.
Arithmetic and interpolation do not implicitly clamp. Use `Clamped`, `WithAlpha`,
`Premultiplied`, `Unpremultiplied`, `Luminance`, `IsFinite`, `IsNormalized`,
`NearlyEquals`, named colour factories and explicit vector conversions.
`Colour32` is an encoding-neutral, four-byte RGBA value. Use `FromLinearRGBA8`
and `ToLinearRGBA8` for linear byte values or `FromSRGB` and `ToSRGB` for
sRGB bytes. Hex values use RRGGBBAA and sRGB RGB channels. Alpha is linear.
Byte conversions clamp and round, mapping NaN to zero. HSV uses linear RGB and
hue in radians, with saturation and value between zero and one.

### Spatial geometry

All fixed-size geometry primitives use float32 by default and offer float64
variants. World bounds use minimum/maximum coordinates in the right-handed world
coordinate system. The following types are available.

| Types | Operations |
|---|---|
| `Bounds2`, `Bounds3` | Construction from points, valid/normalized bounds, centre, size, extents, area/volume, contains, intersection, union, expansion, translation, closest point, distance |
| `Ray2`, `Ray3`, `RayHit2`, `RayHit3` | Unit direction, point at world distance, closest point, geometric raycasts |
| `Segment2`, `Segment3` | Length, direction, interpolation, closest point, distance, bounds; segment-to-segment distance and 2D intersections |
| `Circle`, `Sphere` | Centre, radius, area/volume, containment, closest point, bounds, intersection |
| `Capsule2`, `Capsule3` | Axis segment, radius, containment, closest point, bounds, raycasts, capsule/ball intersection |
| `Triangle2`, `Triangle3` | Area, centroid, barycentric weights, closest point, containment, bounds, raycasts; normal in 3D |
| `Plane` | Unit normal and offset, signed distance, projection, ray intersection, sphere/bounds intersection |
| `OrientedBox2`, `OrientedBox3` | Centre, half extents, angle/quaternion, local coordinates, containment, closest point, bounds, raycast, box intersection |

World bounds `Intersects` includes boundary contact; `Overlaps` requires
positive extent along every axis. Point containment includes the boundary.
Closest-point queries on solid shapes return the point itself if it lies inside.
Plane equations use `dot(Normal, point) = Offset`.

```cpp
Ray3 ray({0, 0, 0}, {1, 0, 0});
Sphere sphere({0, 0, 0}, 2);
RayHit3 hit;
if (Math::Raycast(ray, sphere, hit, 10.0f))
{
    // hit.Distance = 2; hit.Position = (2, 0, 0).
}
```

Ray directions are normalized on construction. A zero/non-finite direction
is invalid; use `TryFromDirection` for checked creation.
Raycasts return the nearest forward surface intersection, including exits
when starting inside solids, and may report distance zero on the boundary.
They return false and leave the hit unchanged on misses. For oblique radial
queries, a computed perpendicular separation one representable intermediate
value above the radius may count as tangent contact to accommodate projection
rounding; this allowance does not grow with distance along the ray.
Closed-solid normals
point outward; a triangle/plane normal follows its winding/construction.
Degenerate surfaces can have zero or nonunique normals. Parallel coplanar
ray/plane pairs have no unique intersection. Scene queries, filtering by
collider, collision response and manifolds belong to the physics layer.

### Polygons and convex hulls

`Polygon2` owns a vertex vector without a repeated closing point. It supports
concave simple polygons, signed area/winding, perimeter, centroid, bounds,
containment, closest point, self-intersection and convexity checks,
segment/polygon intersection and triangulation. Holes and self-intersecting
polygons are not supported. Validate with `IsValid()` after editing vertices.
Point and edge queries assume simple valid geometry. Triangulation returns
indices into the original vertex array in counterclockwise order, skipping
collinear redundant vertices.

```cpp
std::array<Vector2, 5> points{{{0, 0}, {2, 0}, {1, 1}, {2, 2}, {0, 2}}};
Polygon2 polygon{std::span<const Vector2>(points)};
auto indices = polygon.Triangulate();
ConvexHull2 hull = Math::ComputeConvexHull<float32>(std::span<const Vector2>(points));
```

`ConvexHull2` is the ordered convex boundary, generated by a monotone chain.
`ConvexHull3` stores vertices and outward-facing indexed triangles, generated
by incremental hull construction. Both remove duplicate points. Degenerate
point sets produce invalid hulls (no closed volume for planar/linear 3D
input), and 3D construction uses an absolute distance tolerance. Closest-point
queries, containment, bounds and raycasts are available for valid hulls.
Hull construction and polygon triangulation allocate storage; normal point
and ray queries do not allocate. These algorithms use ordinary floating-point
predicates and do not promise exact results for near-degenerate input.

### Splines

`SplineSegment2` and `SplineSegment3` provide linear, quadratic Bézier, cubic
Bézier, uniform Catmull–Rom and cubic Hermite factories with local parameter
0–1. `Evaluate`, `Derivative`, `Tangent` (unit or zero), and
`ApproximateLength` operate on single segments.

```cpp
std::array<Vector2, 3> waypoints{{{0, 0}, {10, 5}, {20, 0}}};
Spline2 path = Spline2::CatmullRom(waypoints);
Vector2 halfway = path.PointAtDistance(path.ApproximateLength() / 2);
```

`Spline2` and `Spline3` own a sequence of continuous segments. Linear and
Catmull–Rom path factories accept waypoint spans and can close the path.
Other families can be assembled from explicit segments. Closed paths must
join their endpoints; their normalized parameters wrap. Open path parameters
clamp. Global parameter time is distributed equally across segments.
Approximate length and distance sampling subdivide segments (32 samples per
segment by default), with no hidden allocation during sampling.

### Projection and frustum culling

```cpp
Rect viewport({0, 0}, {1280, 720});
Matrix4 projection = Math::Perspective(Math::HalfPi<float32>, 1280.f / 720, 0.1f, 100.f,
                                      ClipDepth::ZeroToOne);
Vector3 screen = Math::ProjectToScreen(Vector3(0, 0, -5), projection, viewport, ClipDepth::ZeroToOne);
Vector3 world = Math::UnprojectFromScreen(screen, projection, viewport, ClipDepth::ZeroToOne);
Ray3 picking = Math::ScreenPointToRay(Vector2(640, 360), projection, viewport, ClipDepth::ZeroToOne);
Frustum frustum = Frustum::FromMatrix(projection, ClipDepth::ZeroToOne);
```

Projection uses continuous top-left screen coordinates and normalized depth
0–1, does not clamp or cull points, and accepts an explicit view-projection
matrix and clip depth. Screen rays start on the near plane and point towards
the corresponding far-plane position. Checked `Try` forms leave results
unchanged on failure. `TransformNormal` uses inverse transpose and
normalization; `TransformBounds` returns the enclosing axis-aligned bound for
an affine transformation. Frustum plane normals face inward; classification
of points, spheres, bounds and oriented boxes returns `Outside`,
`Intersecting` or `Inside`. This is a conservative plane-based culling query.

## Numerical contract

The extended geometry types use the same precision conventions. The default
type is float32, with `F` and `D` suffixes for explicit float32 and float64
respectively. The exception is `Colour`, which always uses float32, and
`Colour32`, which stores four bytes.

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
