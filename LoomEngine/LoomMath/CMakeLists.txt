add_library(LoomMath STATIC
        Public/LoomMath.h
        Public/ScalarTypes.h
        Public/Scalar.h
        Public/Vector.h
        Public/Matrix.h
        Public/Quaternion.h
        Public/Transform.h
        Public/Rect.h
        Public/Colour.h
        Public/Geometry.h
        Public/Intersection.h
        Public/Polygon.h
        Public/Spline.h
        Public/Projection.h
        Public/Batch.h
        Private/Batch.cpp
)
include(Private/SIMD/Backends.cmake)

add_library(Loom::Math ALIAS LoomMath)
set_target_properties(LoomMath PROPERTIES EXPORT_NAME Math)
target_compile_features(LoomMath PUBLIC cxx_std_20)
target_include_directories(LoomMath PUBLIC
        $<BUILD_INTERFACE:${CMAKE_CURRENT_SOURCE_DIR}/Public>
        $<INSTALL_INTERFACE:include/LoomMath>)
