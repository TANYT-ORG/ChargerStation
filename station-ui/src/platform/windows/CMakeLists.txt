project(Platform_NT VERSION 1.0 LANGUAGES C CXX)
add_library(Platform_NT STATIC)

target_sources(Platform_NT PRIVATE
    "Platform.cxx"
    "NTRenderBackend.cxx"
    "NTToolbarBackend.cxx"
)

target_link_libraries(Platform_NT
    PRIVATE
        bgfx
    PUBLIC
        Platform_Universal
)

add_library(Platform ALIAS Platform_NT)