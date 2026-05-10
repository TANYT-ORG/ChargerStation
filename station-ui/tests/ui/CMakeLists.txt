# create the testing file and list of tests
set (TestToRun
	TestRootControl.cxx
)
create_test_sourcelist (Tests CommonCxxTests.cxx ${TestToRun})

# add the executable
add_executable (CommonCxxTests ${Tests})

target_link_libraries(CommonCxxTests PRIVATE station-ui)

# Add all the ADD_TEST for each test
foreach (test ${TestsToRun})
	get_filename_component (TName ${test} NAME_WE)
	add_test (NAME ${TName} COMMAND CommonCxxTests ${TName})
endforeach ()