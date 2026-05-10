add_executable(DashboardApp)

target_sources(DashboardApp PRIVATE
	"DashboardApp.cxx"
)

add_custom_command(TARGET DashboardApp POST_BUILD
	COMMAND ${CMAKE_COMMAND} -E copy -t $<TARGET_FILE_DIR:DashboardApp> $<TARGET_RUNTIME_DLLS:DashboardApp>
	COMMAND_EXPAND_LISTS
)

target_link_libraries(DashboardApp PUBLIC station-ui date)
if (SUI_PLATFORM_WEB)
	target_link_libraries(DashboardApp PUBLIC EmscriptenBrowserFile)
endif ()
target_include_directories(DashboardApp PUBLIC ${CMAKE_CURRENT_LIST_DIR})