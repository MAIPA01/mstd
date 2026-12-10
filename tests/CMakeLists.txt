include(GoogleTest)

# region WARNINGS
# strict warnings only for code of this project, they are never forced on users of mstd
add_library(mstd_warnings INTERFACE)
if(CMAKE_CXX_COMPILER_FRONTEND_VARIANT STREQUAL "MSVC" OR MSVC)
	target_compile_options(mstd_warnings INTERFACE /W4 /WX /permissive- /utf-8 /bigobj /Zc:__cplusplus
		$<$<CXX_COMPILER_ID:MSVC>:/Zc:preprocessor>
	)
else()
	target_compile_options(mstd_warnings INTERFACE -Wall -Wextra -Werror)
endif()

# tests check every optional feature of mstd
target_compile_definitions(mstd_warnings INTERFACE MSTD_ENABLE_FOR_EACH_MACROS MSTD_ENABLE_ENUMS_MACROS
	MSTD_ENABLE_CLONE_FUNC_MACROS MSTD_ENABLE_EXTRA_MACROS
)
# endregion

# region MSTD_TARGET
if(MSTD_INSTALL_TEST)
	find_package(mstd 2 REQUIRED COMPONENTS NO_ASSERT_ON_RELEASE FOR_EACH_MACROS ENUMS_MACROS CLONE_FUNC_MACROS EXTRA_MACROS)
	add_library(mstd_tested INTERFACE)
	target_link_libraries(mstd_tested INTERFACE mstd::mstd mstd::FOR_EACH_MACROS mstd::ENUMS_MACROS mstd::CLONE_FUNC_MACROS
		mstd::EXTRA_MACROS
	)
else()
	add_library(mstd_tested ALIAS mstd)
endif()
# endregion

# region TESTS
file(GLOB_RECURSE MSTD_TEST_SOURCES CONFIGURE_DEPENDS ${CMAKE_CURRENT_SOURCE_DIR}/*_tests.cpp)
list(FILTER MSTD_TEST_SOURCES EXCLUDE REGEX "/modules/")

add_executable(mstd-tests ${MSTD_TEST_SOURCES})
target_link_libraries(mstd-tests PRIVATE mstd_tested mstd_warnings GTest::gtest_main)
target_include_directories(mstd-tests PRIVATE ${CMAKE_CURRENT_SOURCE_DIR})
set_target_properties(mstd-tests PROPERTIES CXX_SCAN_FOR_MODULES OFF)
if(NOT MSTD_ENABLE_CLANG_TIDY)
	target_precompile_headers(mstd-tests PRIVATE ${CMAKE_CURRENT_SOURCE_DIR}/pch.hpp)
endif()
gtest_discover_tests(mstd-tests DISCOVERY_MODE PRE_TEST)
# endregion

# region MODULE_TESTS
if(MSTD_BUILD_MODULES OR (MSTD_INSTALL_TEST AND TARGET mstd::modules))
	file(GLOB MSTD_MODULE_TEST_SOURCES CONFIGURE_DEPENDS ${CMAKE_CURRENT_SOURCE_DIR}/modules/*.cpp)
	add_executable(mstd-module-tests ${MSTD_MODULE_TEST_SOURCES})
	target_link_libraries(mstd-module-tests PRIVATE mstd::modules mstd_warnings GTest::gtest_main)
	gtest_discover_tests(mstd-module-tests DISCOVERY_MODE PRE_TEST)
endif()
# endregion

# region CUDA_TESTS
if(MSTD_BUILD_CUDA_TESTS)
	enable_language(CUDA)
	file(GLOB MSTD_CUDA_TEST_SOURCES CONFIGURE_DEPENDS ${CMAKE_CURRENT_SOURCE_DIR}/cuda/*.cu)
	add_executable(mstd-cuda-tests ${MSTD_CUDA_TEST_SOURCES})
	target_link_libraries(mstd-cuda-tests PRIVATE mstd_tested GTest::gtest_main)
	set_target_properties(mstd-cuda-tests PROPERTIES CUDA_STANDARD 17 CUDA_STANDARD_REQUIRED ON)
	gtest_discover_tests(mstd-cuda-tests DISCOVERY_MODE PRE_TEST)
endif()
# endregion

# region TOOLS
if(MSTD_ENABLE_CLANG_TIDY)
	include(clang_tidy)
	mstd_enable_clang_tidy(mstd-tests)
endif()

if(MSTD_BUILD_COVERAGE)
	include(coverage_report)
	mstd_setup_coverage_report(TEST_TARGET mstd-tests FORMAT html)
endif()
# endregion
