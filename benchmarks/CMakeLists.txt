# benchmarks of mstd against the standard library (build in Release):
# cmake --build <build> --target mstd-benchmarks && <build>/benchmarks/mstd-benchmarks
file(GLOB MSTD_BENCHMARK_SOURCES CONFIGURE_DEPENDS ${CMAKE_CURRENT_SOURCE_DIR}/*_benchmarks.cpp)
add_executable(mstd-benchmarks ${MSTD_BENCHMARK_SOURCES})
target_link_libraries(mstd-benchmarks PRIVATE mstd::mstd $<TARGET_NAME_IF_EXISTS:mstd_warnings> benchmark::benchmark_main)
if(MSTD_ENABLE_CLANG_TIDY)
	include(${PROJECT_SOURCE_DIR}/cmake/clang_tidy.cmake)
	mstd_enable_clang_tidy(mstd-benchmarks)
endif()
