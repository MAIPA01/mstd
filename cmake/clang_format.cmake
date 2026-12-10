include_guard(GLOBAL)

find_program(MSTD_CLANG_FORMAT_EXE NAMES clang-format)

if(NOT MSTD_CLANG_FORMAT_EXE)
	message(STATUS "clang-format not found, format targets will not be available")
	return()
endif()

file(GLOB_RECURSE MSTD_FORMAT_FILES CONFIGURE_DEPENDS
	${PROJECT_SOURCE_DIR}/mstd/*.hpp
	${PROJECT_SOURCE_DIR}/mstd/*.mpp
	${PROJECT_SOURCE_DIR}/tests/*.hpp
	${PROJECT_SOURCE_DIR}/tests/*.cpp
	${PROJECT_SOURCE_DIR}/tests/*.cu
	${PROJECT_SOURCE_DIR}/benchmarks/*.cpp
)

add_custom_target(mstd_format
	COMMAND ${MSTD_CLANG_FORMAT_EXE} -i --style=file ${MSTD_FORMAT_FILES}
	WORKING_DIRECTORY ${PROJECT_SOURCE_DIR}
	COMMENT "Formatting mstd sources with clang-format"
	VERBATIM
)

add_custom_target(mstd_format_check
	COMMAND ${MSTD_CLANG_FORMAT_EXE} --dry-run --Werror --style=file ${MSTD_FORMAT_FILES}
	WORKING_DIRECTORY ${PROJECT_SOURCE_DIR}
	COMMENT "Checking formatting of mstd sources with clang-format"
	VERBATIM
)
