set(CPPTRACE_BUILD_TESTING OFF CACHE BOOL "" FORCE)

# Add BGFX
#if (SUI_PLATFORM_ANDROID)
	# Do NOT build tools like shader compiler on android (build your shaders on the host platform, aka YOUR machine, not an android device)
#	set(BGFX_BUILD_TOOLS OFF CACHE BOOL "" FORCE)
#endif ()
set(BGFX_BUILD_EXAMPLES OFF CACHE BOOL "" FORCE)
set(BGFX_BUILD_TESTS OFF CACHE BOOL "" FORCE)
if (SUI_PLATFORM_WEB)
#    set(BGFX_CONFIG_RENDERER_WEBGPU OFF CACHE BOOL "" FORCE)
    set(BGFX_CONFIG_MULTITHREADED OFF CACHE BOOL "" FORCE)
#    set(BGFX_CONFIG_DEFAULT_MAX_ENCODERS 1 CACHE INT "" FORCE)
endif ()
add_subdirectory(bgfx.cmake)

# Add MBedTLS
if (SUI_PLATFORM_ANDROID OR SUI_PLATFORM_LINUX)
    set(MBEDTLS_INCLUDE_DIRS mbedtls/include CACHE STRING "" FORCE)
    set(ENABLE_TESTING OFF CACHE BOOL "" FORCE)
    add_subdirectory(mbedtls)
    set(MBEDTLS_LIBRARY MbedTLS::mbedtls)
    set(MBEDCRYPTO_LIBRARY MbedTLS::mbedcrypto)
    set(MBEDX509_LIBRARY MbedTLS::mbedx509)

    include_directories(mbedtls/include)
endif ()

# add curl
#if (NOT SUI_PLATFORM_WEB)
#    set(CURL_USE_LIBPSL OFF CACHE BOOL "" FORCE)
#    set(BUILD_CURL_EXE OFF CACHE BOOL "" FORCE)
#    set(CURL_WERROR OFF CACHE BOOL "" FORCE)
#    add_subdirectory(curl)
#endif ()

# Add CPR
if (NOT SUI_PLATFORM_WEB)
    if (MINGW)
        set(CPR_USE_SYSTEM_CURL OFF CACHE BOOL "" FORCE)
    endif ()
    #set(CPR_USE_EXISTING_CURL_TARGET ON CACHE BOOL "" FORCE)
    set(CPR_CURL_USE_LIBPSL OFF CACHE BOOL "" FORCE)
    set(CPR_WERROR OFF CACHE BOOL "" FORCE)
    add_subdirectory(cpr)
endif ()

# add date
add_subdirectory(date)

if (SUI_PLATFORM_WEB)
    # Add emscripten-browser-file
    add_library(EmscriptenBrowserFile INTERFACE)
    target_include_directories(EmscriptenBrowserFile INTERFACE ${CMAKE_CURRENT_LIST_DIR}/emscripten-browser-file)
endif ()

# Add FreeType
set(FT_ENABLE_ERROR_STRINGS ON CACHE BOOL "" FORCE)
add_subdirectory(freetype)

# Add glaze
add_subdirectory(glaze)

# Add glm
set(GLM_BUILD_TESTS OFF CACHE BOOL "" FORCE)
add_subdirectory(glm)

# Add libassert
#if (SUI_PLATFORM_OSX)
#    add_subdirectory(libassert)
#endif ()

# Add magic_enum
set(MAGIC_ENUM_OPT_BUILD_EXAMPLES OFF CACHE BOOL "" FORCE)
set(MAGIC_ENUM_OPT_BUILD_TESTS OFF CACHE BOOL "" FORCE)
add_subdirectory(magic_enum)

# Add SDL
set(SDL_EXAMPLES OFF CACHE BOOL "" FORCE)
set(SDL_WERROR OFF CACHE BOOL "" FORCE)
add_subdirectory(SDL)

# Add spdlog
set(SPDLOG_BUILD_SHARED OFF CACHE BOOL "" FORCE)
add_subdirectory(spdlog)

# Add ixws
if (NOT SUI_PLATFORM_WEB)
    if (SUI_PLATFORM_WINDOWS)
        set(USE_ZLIB OFF CACHE BOOL "" FORCE)
    endif ()
    add_subdirectory(IXWebSocket)
endif ()

# Add STB
add_library(stb STATIC)
target_include_directories(stb PUBLIC ${CMAKE_CURRENT_LIST_DIR}/stb/)
target_sources(stb PUBLIC
    "${CMAKE_CURRENT_LIST_DIR}/stbimpl.cxx"
)

# Add type_safe
set(TYPE_SAFE_BUILD_TEST_EXAMPLE OFF CACHE BOOL "" FORCE)
add_subdirectory(type_safe)
