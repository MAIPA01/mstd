# region HEADER FILES
file(GLOB MSTD_HEADERS_DIRS LIST_DIRECTORIES true ${CMAKE_CURRENT_SOURCE_DIR}/include/*)
file(GLOB_RECURSE MSTD_HEADERS CONFIGURE_DEPENDS ${CMAKE_CURRENT_SOURCE_DIR}/include/*/mstd/*.hpp)
# endregion

# region LIBRARY_SETUP
# header-only library: nothing has to be compiled, so it is an INTERFACE library
add_library(mstd INTERFACE)
add_library(mstd::mstd ALIAS mstd)

# every include/<module> directory is a base directory, so all headers are available as <mstd/...>
target_sources(mstd INTERFACE FILE_SET HEADERS BASE_DIRS ${MSTD_HEADERS_DIRS} FILES ${MSTD_HEADERS})
target_compile_features(mstd INTERFACE cxx_std_17)
target_link_libraries(mstd INTERFACE fmt::fmt)

# constexpr functions of the standard library (std::min, std::bit_cast, ...) used in device code
target_compile_options(mstd INTERFACE $<$<COMPILE_LANG_AND_ID:CUDA,NVIDIA>:--expt-relaxed-constexpr>)
# endregion

# region COMPILE_DEFINITIONS
target_compile_definitions(mstd INTERFACE $<BUILD_INTERFACE:
	$<$<BOOL:${MSTD_DISABLE_ASSERT_ON_RELEASE}>:MSTD_DISABLE_ASSERT_ON_RELEASE>
	$<$<BOOL:${MSTD_ENABLE_FOR_EACH_MACROS}>:MSTD_ENABLE_FOR_EACH_MACROS>
	$<$<BOOL:${MSTD_ENABLE_ENUMS_MACROS}>:MSTD_ENABLE_ENUMS_MACROS>
	$<$<BOOL:${MSTD_ENABLE_CLONE_FUNC_MACROS}>:MSTD_ENABLE_CLONE_FUNC_MACROS>
	$<$<BOOL:${MSTD_ENABLE_EXTRA_MACROS}>:MSTD_ENABLE_EXTRA_MACROS>
	$<$<BOOL:${MSTD_ENABLE_ALIGNED_TYPES}>:MSTD_ENABLE_ALIGNED_TYPES>
>)

# FOR_EACH based macros need the conforming preprocessor in MSVC
if(MSTD_ENABLE_FOR_EACH_MACROS OR MSTD_ENABLE_ENUMS_MACROS OR MSTD_ENABLE_CLONE_FUNC_MACROS)
	target_compile_options(mstd INTERFACE $<BUILD_INTERFACE:$<$<COMPILE_LANG_AND_ID:CXX,MSVC>:/Zc:preprocessor>>)
endif()
# endregion

# region MODULES
if(MSTD_BUILD_MODULES)
	if(CMAKE_VERSION VERSION_LESS 3.28)
		message(FATAL_ERROR "MSTD_BUILD_MODULES requires CMake 3.28 or newer")
	endif()

	# without optimizations {fmt} uses #pragma GCC optimize, which GCC cannot write to a module (GCC bug 108080)
	if(CMAKE_CXX_COMPILER_ID STREQUAL "GNU" AND (CMAKE_BUILD_TYPE STREQUAL "" OR CMAKE_BUILD_TYPE STREQUAL "Debug"))
		message(WARNING "GCC builds modules only with optimizations (e.g. CMAKE_BUILD_TYPE=Release), see GCC bug 108080")
	endif()

	file(GLOB MSTD_MODULES CONFIGURE_DEPENDS ${CMAKE_CURRENT_SOURCE_DIR}/include/*/*.mpp)
	set_source_files_properties(${MSTD_MODULES} PROPERTIES LANGUAGE CXX)

	add_library(mstd_modules STATIC)
	add_library(mstd::modules ALIAS mstd_modules)
	target_sources(mstd_modules PUBLIC FILE_SET CXX_MODULES BASE_DIRS ${CMAKE_CURRENT_SOURCE_DIR}/include FILES ${MSTD_MODULES})
	target_compile_features(mstd_modules PUBLIC cxx_std_20)
	target_link_libraries(mstd_modules PUBLIC mstd)
	set_target_properties(mstd_modules PROPERTIES EXPORT_NAME modules)
endif()
# endregion

# region INSTALL
if(MSTD_INSTALL)
	include(GNUInstallDirs)
	include(CMakePackageConfigHelpers)

	set(MSTD_INSTALL_CMAKE_DIR ${CMAKE_INSTALL_LIBDIR}/cmake/mstd)

	if(MSTD_BUILD_MODULES)
		install(TARGETS mstd mstd_modules EXPORT mstdTargets
			FILE_SET HEADERS DESTINATION ${CMAKE_INSTALL_INCLUDEDIR}
			FILE_SET CXX_MODULES DESTINATION ${CMAKE_INSTALL_INCLUDEDIR}/mstd/modules
		)
		install(EXPORT mstdTargets NAMESPACE mstd:: DESTINATION ${MSTD_INSTALL_CMAKE_DIR} CXX_MODULES_DIRECTORY modules)
	else()
		install(TARGETS mstd EXPORT mstdTargets FILE_SET HEADERS DESTINATION ${CMAKE_INSTALL_INCLUDEDIR})
		install(EXPORT mstdTargets NAMESPACE mstd:: DESTINATION ${MSTD_INSTALL_CMAKE_DIR})
		set(MSTD_ARCH_INDEPENDENT ARCH_INDEPENDENT)
	endif()

	configure_package_config_file(${PROJECT_SOURCE_DIR}/cmake/mstdConfig.cmake.in
		${CMAKE_CURRENT_BINARY_DIR}/mstdConfig.cmake
		INSTALL_DESTINATION ${MSTD_INSTALL_CMAKE_DIR}
	)

	# same major version = same ABI
	write_basic_package_version_file(${CMAKE_CURRENT_BINARY_DIR}/mstdConfigVersion.cmake
		VERSION ${PROJECT_VERSION}
		COMPATIBILITY SameMajorVersion
		${MSTD_ARCH_INDEPENDENT}
	)

	install(FILES ${CMAKE_CURRENT_BINARY_DIR}/mstdConfig.cmake ${CMAKE_CURRENT_BINARY_DIR}/mstdConfigVersion.cmake
		DESTINATION ${MSTD_INSTALL_CMAKE_DIR}
	)
endif()
# endregion
