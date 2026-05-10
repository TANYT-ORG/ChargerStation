add_subdirectory(platform)

add_library(station-ui STATIC)

add_subdirectory(assets)
add_subdirectory(draw)
add_subdirectory(event)
add_subdirectory(font)
add_subdirectory(input)
add_subdirectory(render)
add_subdirectory(ui)

target_sources(station-ui PRIVATE
	"App.cxx"
)

target_include_directories(station-ui PUBLIC ${CMAKE_CURRENT_LIST_DIR})
target_link_libraries(station-ui PUBLIC Platform bgfx bimg sui-shaders magic_enum freetype spdlog type_safe glm-header-only stb glaze::glaze)
if (NOT SUI_PLATFORM_WEB)
	target_link_libraries(station-ui PUBLIC cpr::cpr ixwebsocket)
endif ()