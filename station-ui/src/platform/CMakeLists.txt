add_library(Platform_Universal STATIC)

target_sources(Platform_Universal PRIVATE
	"Toolbar.cxx"
	"Window.cxx"
)

# Determine which platform we're building on
# and include that platform's impl
if (SUI_PLATFORM_ANDROID)
	add_subdirectory(android)
elseif (SUI_PLATFORM_OSX)
	add_subdirectory(osx)
elseif (SUI_PLATFORM_WEB)
	add_subdirectory(web)
elseif (SUI_PLATFORM_WINDOWS)
	add_subdirectory(windows)
elseif (SUI_PLATFORM_LINUX)
	add_subdirectory(linux)
else ()
	message(FATAL_ERROR "Unsupported platform")
endif ()

target_link_libraries(Platform_Universal PUBLIC SDL3::SDL3 bgfx bx glm-header-only spdlog)