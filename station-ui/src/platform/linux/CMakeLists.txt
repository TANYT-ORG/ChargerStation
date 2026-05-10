project(Platform_Unix VERSION 1.0 LANGUAGES C CXX)
add_library(Platform_Unix STATIC)

target_sources(Platform_Unix PRIVATE
    "Platform.cxx"
    "UnixRenderBackend.cxx"
    "UnixToolbarBackend.cxx"
)

target_link_libraries(Platform_Unix
    PRIVATE
        bgfx
    PUBLIC
        Platform_Universal
        m
        stdc++
		#libassert::assert
)

add_library(Platform ALIAS Platform_Unix)