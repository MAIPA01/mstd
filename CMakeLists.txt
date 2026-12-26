cmake_minimum_required(VERSION 3.23...4.1)
project(mstd
	VERSION 3.0.0
	DESCRIPTION "Maipa's Standard Library"
	HOMEPAGE_URL "https://github.com/MAIPA01/mstd"
	LANGUAGES CXX
)

# region OPTIONS
option(MSTD_BUILD_TESTS 				"Build mstd tests" 																		${PROJECT_IS_TOP_LEVEL})
option(MSTD_BUILD_EXAMPLES 				"Build examples (run as tests with MSTD_BUILD_TESTS)" 									${PROJECT_IS_TOP_LEVEL})
option(MSTD_BUILD_MODULES 				"Build C++20 modules (import mstd;), requires CMake 3.28+ and Ninja or Visual Studio" 	OFF)
option(MSTD_BUILD_CUDA_TESTS 			"Build tests of vec/mat/quat in CUDA kernels (requires CUDA toolkit)" 					OFF)
option(MSTD_BUILD_HIP_TESTS 			"Build the same kernel tests with HIP (requires ROCm, CMake 3.21+)" 					OFF)
option(MSTD_BUILD_COVERAGE 				"Enable coverage reporting (clang only)"												OFF)
option(MSTD_BUILD_FUZZERS 				"Build libFuzzer targets of number parsing and containers (clang only)" 				OFF)
option(MSTD_BUILD_BENCHMARKS 			"Build benchmarks of function_view and containers (Google Benchmark)" 					OFF)
option(MSTD_ENABLE_SANITIZERS 			"Build tests with AddressSanitizer and UndefinedBehaviorSanitizer (GCC/Clang)" 			OFF)
option(MSTD_ENABLE_THREAD_SANITIZER 	"Build tests with ThreadSanitizer (GCC/Clang)" 											OFF)
option(MSTD_BUILD_DOCUMENTATION 		"Add documentation target (mstd_docs)" 													OFF)

option(MSTD_ENABLE_CLANG_TIDY 			"Run clang-tidy while building tests"													OFF)
option(MSTD_ENABLE_CLANG_FORMAT 		"Add clang-format targets (mstd_format, mstd_format_check)"								${PROJECT_IS_TOP_LEVEL})

option(MSTD_INSTALL 					"Enables installation of this project"													${PROJECT_IS_TOP_LEVEL})
option(MSTD_INSTALL_TEST				"Builds tests against installed mstd (CMAKE_PREFIX_PATH must point to it)" 				OFF)

option(MSTD_FMT_EXTERNAL 				"Enable if you want to use own fmt library (tested and compatible fmt version: 12.1.0)"	OFF)

option(MSTD_DISABLE_ASSERT_ON_RELEASE 	"makes every assert in this library (void)0 on release builds" 							OFF)
option(MSTD_ENABLE_FOR_EACH_MACROS 		"enables FOR_EACH macros" 																OFF)
option(MSTD_ENABLE_ENUMS_MACROS 		"enables ENUM macros" 																	OFF)
option(MSTD_ENABLE_EXTRA_MACROS 		"enables external macros" 																OFF)
option(MSTD_ENABLE_ALIGNED_TYPES 		"aligns vec/mat/quat with size multiple of 16 bytes to 16 bytes (changes ABI)" 		OFF)
# endregion

# C++ sources are not scanned for modules: targets that import modules turn it on (CXX_SCAN_FOR_MODULES), module
# interface units (FILE_SET CXX_MODULES) are always scanned
set(CMAKE_CXX_SCAN_FOR_MODULES OFF)

# full paths, because a module with the same name in the parent project's CMAKE_MODULE_PATH would be found first
include(${PROJECT_SOURCE_DIR}/cmake/third_party.cmake)

if(NOT MSTD_INSTALL_TEST)
	add_subdirectory(src)
endif()

if(MSTD_BUILD_TESTS)
	enable_testing()
	add_subdirectory(tests)
endif()

if(MSTD_BUILD_EXAMPLES)
	add_subdirectory(examples)
endif()

if(MSTD_BUILD_COVERAGE AND MSTD_BUILD_TESTS)
	include(${PROJECT_SOURCE_DIR}/cmake/coverage_report.cmake)
	get_property(MSTD_COVERAGE_EXE_TARGETS GLOBAL PROPERTY MSTD_COVERAGE_EXE_TARGETS)
	mstd_setup_coverage_report(TEST_TARGET mstd-tests EXE_TARGETS ${MSTD_COVERAGE_EXE_TARGETS} FORMAT html)
endif()

if(MSTD_BUILD_BENCHMARKS)
	add_subdirectory(benchmarks)
endif()

if(MSTD_ENABLE_CLANG_FORMAT)
	include(${PROJECT_SOURCE_DIR}/cmake/clang_format.cmake)
endif()

if(MSTD_BUILD_DOCUMENTATION)
	include(${PROJECT_SOURCE_DIR}/cmake/doxygen.cmake)
endif()
