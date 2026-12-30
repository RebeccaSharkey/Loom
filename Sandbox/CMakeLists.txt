set(LOOM_SANDBOX_SOURCES
        Source/SandboxApp.cpp
)

add_executable(LoomSandbox ${LOOM_SANDBOX_SOURCES})

target_link_libraries(LoomSandbox PRIVATE
        Loom::Core
        Loom::Math
        Loom::Render2D
)
