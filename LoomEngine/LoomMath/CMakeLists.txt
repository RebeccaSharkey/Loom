add_library(LoomMath STATIC
        Public/Math/Math.h
        Public/Math/ScalarTypes.h
        Public/Math/Scalar.h
        Public/Math/Vector.h
        Public/Math/Matrix.h
        Public/Math/Quaternion.h
        Public/Math/Transform.h
        Public/Math/Batch.h
        Private/Math/Batch.cpp
)
include(Private/Math/SIMD/Backends.cmake)

add_library(Loom::Math ALIAS LoomMath)
set_target_properties(LoomMath PROPERTIES EXPORT_NAME Math)
target_compile_features(LoomMath PUBLIC cxx_std_20)
target_include_directories(LoomMath PUBLIC
        $<BUILD_INTERFACE:${CMAKE_CURRENT_SOURCE_DIR}/Public>
        $<INSTALL_INTERFACE:include/LoomMath>)
