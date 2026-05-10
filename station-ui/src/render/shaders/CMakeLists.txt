add_library(sui-shaders INTERFACE)

set(SUI_SHADER_DIR ${SUI_PROJECT_ROOT}/shaders)

if (NOT SUI_PLATFORM_ANDROID)
	bgfx_compile_shaders(
		TYPE VERTEX
		SHADERS vs_poly.sc vs_circle.sc vs_blit.sc
		VARYING_DEF ${CMAKE_CURRENT_LIST_DIR}/varying.def.sc
		OUTPUT_DIR ${SUI_SHADER_DIR}
		AS_HEADERS
		INCLUDE_DIRS ${CMAKE_SOURCE_DIR}/deps/bgfx.cmake/bgfx/src
	)
	bgfx_compile_shaders(
		TYPE FRAGMENT
		SHADERS fs_poly.sc fs_circle.sc fs_rounded_rect.sc fs_blit.sc fs_blur.sc fs_tunnel.sc fs_menger.sc fs_fractal.sc
		VARYING_DEF ${CMAKE_CURRENT_LIST_DIR}/varying.def.sc
		OUTPUT_DIR ${SUI_SHADER_DIR}
		AS_HEADERS
		INCLUDE_DIRS ${CMAKE_SOURCE_DIR}/deps/bgfx.cmake/bgfx/src
	)
	bgfx_compile_shaders(
		TYPE VERTEX
		SHADERS vs_font.sc
		VARYING_DEF ${CMAKE_CURRENT_LIST_DIR}/varying_font.def.sc
		OUTPUT_DIR ${SUI_SHADER_DIR}
		AS_HEADERS
		INCLUDE_DIRS ${CMAKE_SOURCE_DIR}/deps/bgfx.cmake/bgfx/src
	)
	bgfx_compile_shaders(
		TYPE FRAGMENT
		SHADERS fs_font.sc
		VARYING_DEF ${CMAKE_CURRENT_LIST_DIR}/varying_font.def.sc
		OUTPUT_DIR ${SUI_SHADER_DIR}
		AS_HEADERS
		INCLUDE_DIRS ${CMAKE_SOURCE_DIR}/deps/bgfx.cmake/bgfx/src
	)

	target_sources(sui-shaders PRIVATE
		fs_blit.sc
		fs_blur.sc
		fs_poly.sc
		fs_circle.sc
		fs_rounded_rect.sc
		fs_font.sc
		fs_fractal.sc
		fs_tunnel.sc
		fs_menger.sc
		vs_blit.sc
		vs_circle.sc
		vs_font.sc
		vs_poly.sc
	)
endif ()

target_include_directories(sui-shaders INTERFACE ${SUI_SHADER_DIR})

message("Shaders compile to: ${SUI_SHADER_DIR}")
