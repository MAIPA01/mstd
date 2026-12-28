# every example is a program mstd-example-<name> (examples/<name>/main.cpp) and a ctest test (label examples): the
# output has to contain the lines listed after "// Output:" in the comment at the top of main.cpp
set(MSTD_EXAMPLES
	vectors
	transforms
	containers
	events
	function_view
	expected
	flags_and_enums
	strings
	id_manager
)

if(MSTD_ENABLE_CLANG_TIDY)
	include(${PROJECT_SOURCE_DIR}/cmake/clang_tidy.cmake)
endif()

foreach(MSTD_EXAMPLE ${MSTD_EXAMPLES})
	set(MSTD_EXAMPLE_TARGET mstd-example-${MSTD_EXAMPLE})
	set(MSTD_EXAMPLE_SOURCE ${CMAKE_CURRENT_SOURCE_DIR}/${MSTD_EXAMPLE}/main.cpp)
	add_executable(${MSTD_EXAMPLE_TARGET} ${MSTD_EXAMPLE_SOURCE})
	# mstd_tested is the installed package in the installation test
	if(TARGET mstd_tested)
		target_link_libraries(${MSTD_EXAMPLE_TARGET} PRIVATE mstd_tested mstd_warnings)
	else()
		target_link_libraries(${MSTD_EXAMPLE_TARGET} PRIVATE mstd::mstd)
	endif()

	if(MSTD_ENABLE_CLANG_TIDY)
		mstd_enable_clang_tidy(${MSTD_EXAMPLE_TARGET})
	endif()

	if(MSTD_BUILD_TESTS)
		# expected output: the comment lines after "// Output:" (every line has to be printed, in this order)
		file(STRINGS ${MSTD_EXAMPLE_SOURCE} MSTD_EXAMPLE_LINES)
		set(MSTD_EXAMPLE_OUTPUT "")
		set(MSTD_EXAMPLE_IN_OUTPUT FALSE)
		foreach(MSTD_EXAMPLE_LINE IN LISTS MSTD_EXAMPLE_LINES)
			if(MSTD_EXAMPLE_LINE STREQUAL "// Output:")
				set(MSTD_EXAMPLE_IN_OUTPUT TRUE)
			elseif(MSTD_EXAMPLE_IN_OUTPUT AND MSTD_EXAMPLE_LINE MATCHES "^// (.*)$")
				string(REGEX REPLACE "([][+.*()^$?|\\\\])" "\\\\\\1" MSTD_EXAMPLE_ESCAPED "${CMAKE_MATCH_1}")
				string(APPEND MSTD_EXAMPLE_OUTPUT "${MSTD_EXAMPLE_ESCAPED}\n")
			elseif(MSTD_EXAMPLE_IN_OUTPUT)
				break()
			endif()
		endforeach()
		if(MSTD_EXAMPLE_OUTPUT STREQUAL "")
			message(FATAL_ERROR "examples/${MSTD_EXAMPLE}/main.cpp has no \"// Output:\" comment")
		endif()

		add_test(NAME mstd-example-${MSTD_EXAMPLE} COMMAND ${MSTD_EXAMPLE_TARGET})
		set_tests_properties(mstd-example-${MSTD_EXAMPLE} PROPERTIES
			LABELS examples PASS_REGULAR_EXPRESSION "${MSTD_EXAMPLE_OUTPUT}"
		)
		set_property(GLOBAL APPEND PROPERTY MSTD_COVERAGE_EXE_TARGETS ${MSTD_EXAMPLE_TARGET})
	endif()
endforeach()
