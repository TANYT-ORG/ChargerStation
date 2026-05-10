project(Platform_Web VERSION 1.0 LANGUAGES C CXX)
add_library(Platform_Web STATIC)

target_sources(Platform_Web PRIVATE
	"Platform.cxx"
	"WebRenderBackend.cxx"
)

target_link_libraries(Platform_Web
	PRIVATE
	bgfx
	PUBLIC
	Platform_Universal
	websocket.js
)

add_library(Platform ALIAS Platform_Web)

target_compile_options(DashboardApp PRIVATE
	-Wall
	-Wextra
	-Werror=return-type
	-fexceptions
)

target_link_options(DashboardApp PRIVATE
	-sMIN_WEBGL_VERSION=1
	-sMAX_WEBGL_VERSION=2
	-sEXCEPTION_DEBUG
	-sASSERTIONS=1
	-sDISABLE_EXCEPTION_CATCHING=0
	-sUSE_SDL=3
	-sGL_ENABLE_GET_PROC_ADDRESS
	-sEXPORTED_RUNTIME_METHODS=[ccall,HEAPU8]
	-sEXPORTED_FUNCTIONS=[_main,_malloc,_free]
	-sALLOW_MEMORY_GROWTH=1
	-sEXCEPTION_STACK_TRACES=1
	-sEXIT_RUNTIME=1
	-sFETCH
	-sABORT_ON_WASM_EXCEPTIONS=1
	--bind
	--use-preload-plugins
	--preload-file=${SUI_PROJECT_ROOT}/assets/
	-static
)

target_link_options(DashboardApp PRIVATE
	$<$<CONFIG:Debug>:-gsource-map>
)

target_link_options(DashboardApp PRIVATE
	$<$<CONFIG:Release>:-Os>
	$<$<CONFIG:Release>:--shell-file=${CMAKE_CURRENT_LIST_DIR}/shell_minimal.html>
)

set_target_properties(DashboardApp PROPERTIES SUFFIX ".html")