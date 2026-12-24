include_guard(GLOBAL)

option(MSTD_CLANG_TIDY_WARNINGS_AS_ERRORS "Treat clang-tidy warnings as errors" ON)

# runs clang-tidy on every source of TARGET while it is compiled (config: the nearest .clang-tidy file or CONFIG, e.g.
# for generated sources outside the repository), headers of mstd are checked through the sources which include them
function(mstd_enable_clang_tidy TARGET)
	cmake_parse_arguments(PARSE_ARGV 1 CLANG_TIDY "" "CONFIG" "")
	find_program(MSTD_CLANG_TIDY_EXE NAMES clang-tidy REQUIRED)

	set(MSTD_CLANG_TIDY_COMMAND ${MSTD_CLANG_TIDY_EXE}
		--header-filter=^${PROJECT_SOURCE_DIR}/src/.*
		--quiet
	)

	if(DEFINED CLANG_TIDY_CONFIG)
		list(APPEND MSTD_CLANG_TIDY_COMMAND --config-file=${CLANG_TIDY_CONFIG})
	endif()

	if(MSTD_CLANG_TIDY_WARNINGS_AS_ERRORS)
		list(APPEND MSTD_CLANG_TIDY_COMMAND --warnings-as-errors=*)
	endif()

	# MSVC specific flags are not understood by clang-tidy
	if(MSVC)
		list(APPEND MSTD_CLANG_TIDY_COMMAND --extra-arg=/EHsc)
	endif()

	set_target_properties(${TARGET} PROPERTIES CXX_CLANG_TIDY "${MSTD_CLANG_TIDY_COMMAND}")
	message(STATUS "clang-tidy enabled for target: ${TARGET}")
endfunction()
