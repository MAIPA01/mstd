include(GoogleTest)

# region WARNINGS
# strict warnings only for code of this project, they are never forced on users of mstd
add_library(mstd_warnings INTERFACE)
if(CMAKE_CXX_COMPILER_FRONTEND_VARIANT STREQUAL "MSVC" OR MSVC)
	target_compile_options(mstd_warnings INTERFACE /W4 /WX /permissive- /utf-8 /bigobj /Zc:__cplusplus
		$<$<CXX_COMPILER_ID:MSVC>:/Zc:preprocessor>
		# Visual Studio 2022 also reports constants in the conditions of asserts
		$<$<AND:$<CXX_COMPILER_ID:MSVC>,$<VERSION_LESS:$<CXX_COMPILER_VERSION>,19.50>>:/wd4127>
	)
else()
	target_compile_options(mstd_warnings INTERFACE -Wall -Wextra -Wpedantic -Werror
		# #pragma region is known since GCC 13
		$<$<AND:$<CXX_COMPILER_ID:GNU>,$<VERSION_LESS:$<CXX_COMPILER_VERSION>,13>>:-Wno-unknown-pragmas>
	)
endif()

if(MSTD_ENABLE_SANITIZERS OR MSTD_ENABLE_THREAD_SANITIZER)
	if(MSVC)
		message(FATAL_ERROR "MSTD_ENABLE_SANITIZERS and MSTD_ENABLE_THREAD_SANITIZER require GCC or Clang")
	endif()
	if(MSTD_ENABLE_SANITIZERS AND MSTD_ENABLE_THREAD_SANITIZER)
		message(FATAL_ERROR "ThreadSanitizer cannot be combined with AddressSanitizer")
	endif()
	if(MSTD_ENABLE_THREAD_SANITIZER)
		set(MSTD_SANITIZER_FLAGS -fsanitize=thread -fno-omit-frame-pointer)
	else()
		set(MSTD_SANITIZER_FLAGS -fsanitize=address,undefined -fno-sanitize-recover=all -fno-omit-frame-pointer)
	endif()
	target_compile_options(mstd_warnings INTERFACE ${MSTD_SANITIZER_FLAGS})
	target_link_options(mstd_warnings INTERFACE ${MSTD_SANITIZER_FLAGS})
endif()

# tests check every optional feature of mstd
target_compile_definitions(mstd_warnings INTERFACE MSTD_ENABLE_FOR_EACH_MACROS MSTD_ENABLE_ENUMS_MACROS
	MSTD_ENABLE_EXTRA_MACROS
	# the version macros of config.hpp are compared with the version of the project
	MSTD_TEST_VERSION_STRING="${PROJECT_VERSION}" MSTD_TEST_VERSION_MAJOR=${PROJECT_VERSION_MAJOR}
	MSTD_TEST_VERSION_MINOR=${PROJECT_VERSION_MINOR} MSTD_TEST_VERSION_PATCH=${PROJECT_VERSION_PATCH}
)
# endregion

# region MSTD_TARGET
if(MSTD_INSTALL_TEST)
	find_package(mstd ${PROJECT_VERSION_MAJOR} REQUIRED COMPONENTS no_assert_on_release for_each_macros enums_macros extra_macros)
	add_library(mstd_tested INTERFACE)
	target_link_libraries(mstd_tested INTERFACE mstd::mstd mstd::for_each_macros mstd::enums_macros mstd::extra_macros
	)
	if(MSTD_ENABLE_ALIGNED_TYPES)
		find_package(mstd ${PROJECT_VERSION_MAJOR} REQUIRED COMPONENTS aligned_types)
		target_link_libraries(mstd_tested INTERFACE mstd::aligned_types)
	endif()
	if(MSTD_BUILD_MODULES)
		find_package(mstd ${PROJECT_VERSION_MAJOR} REQUIRED COMPONENTS modules)
	endif()
else()
	add_library(mstd_tested ALIAS mstd)
endif()
# endregion

# region TESTS
file(GLOB_RECURSE MSTD_TEST_SOURCES CONFIGURE_DEPENDS ${CMAKE_CURRENT_SOURCE_DIR}/*_tests.cpp)
list(FILTER MSTD_TEST_SOURCES EXCLUDE REGEX "/modules/")
list(APPEND MSTD_TEST_SOURCES ${CMAKE_CURRENT_SOURCE_DIR}/test_environment.cpp)

add_executable(mstd-tests ${MSTD_TEST_SOURCES})
target_link_libraries(mstd-tests PRIVATE mstd_tested mstd_warnings GTest::gtest_main)
target_include_directories(mstd-tests PRIVATE ${CMAKE_CURRENT_SOURCE_DIR})
# clang-tidy does not read a PCH of another version of Clang, Clang has no coverage mapping of code from a PCH
if(NOT MSTD_ENABLE_CLANG_TIDY AND NOT MSTD_BUILD_COVERAGE)
	target_precompile_headers(mstd-tests PRIVATE ${CMAKE_CURRENT_SOURCE_DIR}/pch.hpp)
endif()
gtest_discover_tests(mstd-tests DISCOVERY_MODE PRE_TEST)
# endregion

# region NO_EXCEPTIONS_TEST
# mstd compiles and works without exceptions
if(NOT MSVC)
	add_executable(mstd-no-exceptions-test ${CMAKE_CURRENT_SOURCE_DIR}/no_exceptions/no_exceptions.cpp)
	target_link_libraries(mstd-no-exceptions-test PRIVATE mstd_tested mstd_warnings)
	target_compile_options(mstd-no-exceptions-test PRIVATE -fno-exceptions)
	add_test(NAME mstd-no-exceptions-test COMMAND mstd-no-exceptions-test)
endif()
# endregion

# region MODULE_TESTS
if(MSTD_BUILD_MODULES)
	file(GLOB MSTD_MODULE_TEST_SOURCES CONFIGURE_DEPENDS ${CMAKE_CURRENT_SOURCE_DIR}/modules/*.cpp)
	add_executable(mstd-module-tests ${MSTD_MODULE_TEST_SOURCES} ${CMAKE_CURRENT_SOURCE_DIR}/test_environment.cpp)
	target_include_directories(mstd-module-tests PRIVATE ${CMAKE_CURRENT_SOURCE_DIR})
	target_link_libraries(mstd-module-tests PRIVATE mstd::modules mstd_warnings GTest::gtest_main)
	set_target_properties(mstd-module-tests PROPERTIES CXX_SCAN_FOR_MODULES ON)
	gtest_discover_tests(mstd-module-tests DISCOVERY_MODE PRE_TEST)
endif()
# endregion

# region CUDA_TESTS
# the same sources are compiled as CUDA or (MSTD_BUILD_HIP_TESTS) as HIP
if(MSTD_BUILD_CUDA_TESTS OR MSTD_BUILD_HIP_TESTS)
	if(MSTD_BUILD_HIP_TESTS)
		set(MSTD_GPU_LANGUAGE HIP)
	else()
		set(MSTD_GPU_LANGUAGE CUDA)
	endif()
	# the compiler module of HIP (Clang) replaces CMAKE_PCH_PROLOGUE of the directory, the C++ PCH needs its own one
	set(MSTD_CXX_PCH_PROLOGUE "${CMAKE_PCH_PROLOGUE}")
	enable_language(${MSTD_GPU_LANGUAGE})
	set(CMAKE_PCH_PROLOGUE "${MSTD_CXX_PCH_PROLOGUE}")
	file(GLOB MSTD_CUDA_TEST_SOURCES CONFIGURE_DEPENDS ${CMAKE_CURRENT_SOURCE_DIR}/cuda/*.cu)
	set_source_files_properties(${MSTD_CUDA_TEST_SOURCES} PROPERTIES LANGUAGE ${MSTD_GPU_LANGUAGE})
	add_executable(mstd-cuda-tests ${MSTD_CUDA_TEST_SOURCES})
	target_link_libraries(mstd-cuda-tests PRIVATE mstd_tested GTest::gtest_main)
	set_target_properties(mstd-cuda-tests PROPERTIES ${MSTD_GPU_LANGUAGE}_STANDARD 17 ${MSTD_GPU_LANGUAGE}_STANDARD_REQUIRED ON)
	gtest_discover_tests(mstd-cuda-tests DISCOVERY_MODE PRE_TEST)
endif()
# endregion

# region FUZZERS
# libFuzzer targets, every one is also a short ctest (run them longer with: <target> -max_total_time=60)
if(MSTD_BUILD_FUZZERS)
	if(NOT CMAKE_CXX_COMPILER_ID MATCHES "Clang")
		message(FATAL_ERROR "MSTD_BUILD_FUZZERS requires clang (libFuzzer)")
	endif()
	file(GLOB MSTD_FUZZ_SOURCES CONFIGURE_DEPENDS ${CMAKE_CURRENT_SOURCE_DIR}/fuzz/fuzz_*.cpp)
	foreach(MSTD_FUZZ_SOURCE ${MSTD_FUZZ_SOURCES})
		get_filename_component(MSTD_FUZZ_NAME ${MSTD_FUZZ_SOURCE} NAME_WE)
		add_executable(${MSTD_FUZZ_NAME} ${MSTD_FUZZ_SOURCE})
		target_link_libraries(${MSTD_FUZZ_NAME} PRIVATE mstd_tested mstd_warnings)
		target_compile_options(${MSTD_FUZZ_NAME} PRIVATE -fsanitize=fuzzer,address,undefined -fno-sanitize-recover=all)
		target_link_options(${MSTD_FUZZ_NAME} PRIVATE -fsanitize=fuzzer,address,undefined)
		add_test(NAME ${MSTD_FUZZ_NAME} COMMAND ${MSTD_FUZZ_NAME} -runs=20000)
	endforeach()
endif()
# endregion

# region TOOLS
if(MSTD_ENABLE_CLANG_TIDY)
	include(${PROJECT_SOURCE_DIR}/cmake/clang_tidy.cmake)
	mstd_enable_clang_tidy(mstd-tests)
	if(TARGET mstd_header_check)
		mstd_enable_clang_tidy(mstd_header_check CONFIG ${PROJECT_SOURCE_DIR}/.clang-tidy)
	endif()
endif()

# every test program goes to one coverage report (CMakeLists.txt adds the examples)
if(TARGET mstd-module-tests)
	set_property(GLOBAL APPEND PROPERTY MSTD_COVERAGE_EXE_TARGETS mstd-module-tests)
endif()
# endregion
