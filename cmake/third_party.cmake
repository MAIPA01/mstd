if(NOT MSTD_FMT_EXTERNAL AND NOT TARGET fmt::fmt)
	set(_MSTD_DOWNLOAD_FMT ON)
endif()

if(MSTD_BUILD_TESTS AND NOT TARGET GTest::gtest_main)
	set(_MSTD_DOWNLOAD_GTEST ON)
endif()

if(_MSTD_DOWNLOAD_FMT OR _MSTD_DOWNLOAD_GTEST)
	include(get_cpm)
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
endif()
