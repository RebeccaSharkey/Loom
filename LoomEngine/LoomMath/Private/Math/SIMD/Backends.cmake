# Optional instructions live only in non-LTO, non-unity translation units.
option(LOOM_MATH_SIMD "Build runtime-gated x86-64 batch kernels" ON)

set(math_dir "${CMAKE_CURRENT_LIST_DIR}")
set(math_sources ${math_dir}/Scalar.cpp ${math_dir}/Auto.cpp ${math_dir}/Dispatch.cpp)
if(CMAKE_CXX_COMPILER_ID STREQUAL "MSVC")
    set(no_lto /GL-)
    set(avx_flags /arch:AVX)
    set(avx2_flags /arch:AVX2)
    set(fma_flags /arch:AVX2)
elseif(CMAKE_CXX_COMPILER_ID MATCHES "GNU|Clang" AND NOT MSVC)
    set(no_lto -fno-lto)
    if(CMAKE_CXX_COMPILER_ID MATCHES "Clang")
        set(scalar_flags -fno-vectorize -fno-slp-vectorize)
    else()
        set(scalar_flags -fno-tree-vectorize)
    endif()
    set(sse41_flags -msse4.1)
    set(avx_flags -mavx)
    set(avx2_flags -mavx2 -mno-fma)
    set(fma_flags -mavx2 -mfma)
endif()

set_property(SOURCE ${math_dir}/Scalar.cpp APPEND PROPERTY COMPILE_OPTIONS ${scalar_flags})

if(LOOM_MATH_SIMD AND avx_flags AND CMAKE_SIZEOF_VOID_P EQUAL 8 AND
   ((MSVC AND CMAKE_CXX_COMPILER_ARCHITECTURE_ID STREQUAL "x64") OR
    (NOT MSVC AND CMAKE_SYSTEM_PROCESSOR MATCHES "^(x86_64|AMD64|amd64)$" AND NOT CMAKE_OSX_ARCHITECTURES)))
    set_property(SOURCE ${math_dir}/Dispatch.cpp APPEND PROPERTY COMPILE_DEFINITIONS LOOM_MATH_X64)
    list(APPEND math_sources ${math_dir}/SSE2.cpp ${math_dir}/SSE41.cpp
         ${math_dir}/AVX.cpp ${math_dir}/AVX2.cpp ${math_dir}/AVX2FMA.cpp)
    set_property(SOURCE ${math_dir}/SSE41.cpp APPEND PROPERTY COMPILE_OPTIONS ${sse41_flags})
    set_property(SOURCE ${math_dir}/AVX.cpp APPEND PROPERTY COMPILE_OPTIONS ${avx_flags})
    set_property(SOURCE ${math_dir}/AVX2.cpp APPEND PROPERTY COMPILE_OPTIONS ${avx2_flags})
    set_property(SOURCE ${math_dir}/AVX2FMA.cpp APPEND PROPERTY COMPILE_OPTIONS ${fma_flags})
endif()

set_property(SOURCE ${math_sources} APPEND PROPERTY COMPILE_OPTIONS ${no_lto})
set_property(SOURCE ${math_sources} PROPERTY SKIP_UNITY_BUILD_INCLUSION ON)
target_sources(LoomMath PRIVATE ${math_sources}
    ${math_dir}/Features.h
    ${math_dir}/Kernels.h
    ${math_dir}/Portable.inl
    ${math_dir}/Simd.inl
    ${math_dir}/SSE.inl
    ${math_dir}/AVX.inl
)
