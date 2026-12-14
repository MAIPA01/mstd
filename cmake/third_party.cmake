if(NOT MSTD_FMT_EXTERNAL AND NOT TARGET fmt::fmt)
	set(_MSTD_DOWNLOAD_FMT ON)
endif()

if(MSTD_BUILD_TESTS AND NOT TARGET GTest::gtest_main)
	set(_MSTD_DOWNLOAD_GTEST ON)
endif()

if(MSTD_BUILD_BENCHMARKS AND NOT TARGET benchmark::benchmark_main)
	set(_MSTD_DOWNLOAD_BENCHMARK ON)
endif()

if(_MSTD_DOWNLOAD_FMT OR _MSTD_DOWNLOAD_GTEST OR _MSTD_DOWNLOAD_BENCHMARK)
	include(${CMAKE_CURRENT_LIST_DIR}/get_cpm.cmake)
endif()

# FMT
if(_MSTD_DOWNLOAD_FMT)
	CPMAddPackage(NAME fmt GITHUB_REPOSITORY fmtlib/fmt GIT_TAG 12.1.0 SYSTEM ON OPTIONS "FMT_INSTALL ${MSTD_INSTALL}")
elseif(NOT TARGET fmt::fmt)
	find_package(fmt REQUIRED)
endif()

# GOOGLE TESTS
if(_MSTD_DOWNLOAD_GTEST)
	CPMAddPackage(NAME googletest GITHUB_REPOSITORY google/googletest GIT_TAG v1.17.0 SYSTEM ON
		OPTIONS "INSTALL_GTEST OFF" "gtest_force_shared_crt ON"
	)
	# googletest builds itself with -WX for MSVC and clang-cl, Clang 21+ warns in gtest-printers.h (char8_t to char32_t,
	# -Wcharacter-conversion, googletest issue 4762)
	if(MSVC)
		foreach(target gtest gtest_main gmock gmock_main)
			if(TARGET ${target})
				target_compile_options(${target} PRIVATE /WX-)
			endif()
		endforeach()
	endif()
endif()

# GOOGLE BENCHMARK
if(_MSTD_DOWNLOAD_BENCHMARK)
	CPMAddPackage(NAME benchmark GITHUB_REPOSITORY google/benchmark GIT_TAG v1.9.5 SYSTEM ON
		OPTIONS "BENCHMARK_ENABLE_TESTING OFF" "BENCHMARK_ENABLE_INSTALL OFF" "BENCHMARK_INSTALL_DOCS OFF"
	)
endif()
