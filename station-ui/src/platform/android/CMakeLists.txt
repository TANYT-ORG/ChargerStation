project(Platform_Android VERSION 1.0 LANGUAGES C CXX)
add_library(Platform_Android STATIC)

target_sources(Platform_Android PRIVATE
	"Platform.cxx"
	"AndroidRenderBackend.cxx"
)

target_compile_definitions(Platform_Android PUBLIC BGFX_CONFIG_RENDERER_USE_EXTENSIONS=0)

target_link_libraries(Platform_Android
	PRIVATE
	EGL
	GLESv3
	jnigraphics
	android
	log

	bgfx

	PUBLIC
	Platform_Universal
)

add_library(Platform ALIAS Platform_Android)