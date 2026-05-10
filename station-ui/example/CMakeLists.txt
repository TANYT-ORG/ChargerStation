add_executable(ExampleApp)

target_sources(ExampleApp PRIVATE
	"ExampleApp.cxx"
)

add_custom_command(TARGET ExampleApp POST_BUILD
	COMMAND ${CMAKE_COMMAND} -E copy -t $<TARGET_FILE_DIR:ExampleApp> $<TARGET_RUNTIME_DLLS:ExampleApp>
	COMMAND_EXPAND_LISTS
)

target_link_libraries(ExampleApp PUBLIC station-ui date)
target_include_directories(ExampleApp PUBLIC ${CMAKE_CURRENT_LIST_DIR})