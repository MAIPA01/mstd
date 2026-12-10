/*
 * mstd - Maipa's Standard Library
 *
 * Licensed under the BSD 3-Clause License with Attribution Requirement.
 * See the LICENSE file for details: https://github.com/MAIPA01/mstd/blob/main/LICENSE
 *
 * Copyright (c) 2025, Patryk Antosik (MAIPA01)
 */

#pragma once
#ifndef _MSTD_CONFIG_HPP_
	#define _MSTD_CONFIG_HPP_

	#pragma region VERSION
	#define MSTD_VERSION_MAJOR 2
	#define MSTD_VERSION_MINOR 0
	#define MSTD_VERSION_PATCH 0

	#define _MSTD_STRINGIFY_HELPER(x) #x

	#define _MSTD_VERSION_TO_STRING(major, minor, patch)                                                  \
		_MSTD_STRINGIFY_HELPER(major) "." _MSTD_STRINGIFY_HELPER(minor) "." _MSTD_STRINGIFY_HELPER(patch)
	#define _MSTD_VERSION_TO_INT(major, minor, patch) (((major) * 10'000) + ((minor) * 100) + (patch))

	#define MSTD_VERSION_STRING _MSTD_VERSION_TO_STRING(MSTD_VERSION_MAJOR, MSTD_VERSION_MINOR, MSTD_VERSION_PATCH)
	#define MSTD_VERSION_INT	_MSTD_VERSION_TO_INT(MSTD_VERSION_MAJOR, MSTD_VERSION_MINOR, MSTD_VERSION_PATCH)
	#define MSTD_VERSION		MSTD_VERSION_STRING
	#pragma endregion

	#pragma region LAST_UPDATE
	#define MSTD_LAST_UPDATE_DAY   10
	#define MSTD_LAST_UPDATE_MONTH 12
	#define MSTD_LAST_UPDATE_YEAR  2026

	#define _MSTD_LAST_UPDATE_DATE_HELPER(day, month, year)                                            \
		_MSTD_STRINGIFY_HELPER(day) "." _MSTD_STRINGIFY_HELPER(month) "." _MSTD_STRINGIFY_HELPER(year)

	#define MSTD_LAST_UPDATE_DATE                                                                          \
		_MSTD_LAST_UPDATE_DATE_HELPER(MSTD_LAST_UPDATE_DAY, MSTD_LAST_UPDATE_MONTH, MSTD_LAST_UPDATE_YEAR)
	#pragma endregion

	#pragma region VERSION_CHECKS
// digit separators in #if are not supported by some preprocessors (e.g. clang-scan-deps)
// clang-format off
	// MSVC reports 199711L in __cplusplus unless /Zc:__cplusplus is used, _MSVC_LANG is always correct
	#if defined(_MSVC_LANG) && _MSVC_LANG > __cplusplus
		#define _MSTD_CPLUSPLUS _MSVC_LANG
	#else
		#define _MSTD_CPLUSPLUS __cplusplus
	#endif

	#if _MSTD_CPLUSPLUS < 201703L
		#error "mstd requires C++17 or newer"
	#endif

	#if __has_include(<version>)
		#include <version>
	#endif

	#define _MSTD_HAS_CXX17 1

	#if _MSTD_CPLUSPLUS >= 202002L && defined(__cpp_concepts) && __cpp_concepts >= 201907L
		#define _MSTD_HAS_CXX20 1
	#else
		#define _MSTD_HAS_CXX20 0
	#endif

	// GCC 13 reports 202100L and MSVC /std:c++latest 202004L for C++23
	#if _MSTD_HAS_CXX20 && _MSTD_CPLUSPLUS > 202002L
		#define _MSTD_HAS_CXX23 1
	#else
		#define _MSTD_HAS_CXX23 0
	#endif

	#if defined(__cpp_lib_byteswap) && __cpp_lib_byteswap >= 202110L
		#define _MSTD_HAS_BYTESWAP 1
	#else
		#define _MSTD_HAS_BYTESWAP 0
	#endif

	#if defined(__cpp_multidimensional_subscript) && __cpp_multidimensional_subscript >= 202110L
		#define _MSTD_HAS_MULTIDIMENSIONAL_SUBSCRIPT 1
	#else
		#define _MSTD_HAS_MULTIDIMENSIONAL_SUBSCRIPT 0
	#endif
	// clang-format on
	#pragma endregion

	#pragma region PRAGMA_MESSAGES
	#define _MSTD_STRINGIZE_(S) #S
	#define _MSTD_STRINGIZE(S)	_MSTD_STRINGIZE_(S)

	#define _MSTD_PRAGMA(PRAGMA)		  _Pragma(#PRAGMA)
	#define _MSTD_PRAGMA_MESSAGE(MESSAGE) _MSTD_PRAGMA(message(MESSAGE))
	#define _MSTD_MESSAGE(MESSAGE)		  _MSTD_PRAGMA_MESSAGE(__FILE__ "(" _MSTD_STRINGIZE(__LINE__) "): " MESSAGE)

	#define _MSTD_WARNING(MESSAGE) _MSTD_MESSAGE("warning: " MESSAGE)
	#define _MSTD_ERROR(MESSAGE)   static_assert(false, "error: " MESSAGE)
	#pragma endregion

	#pragma region CUDA
	// functions marked with this macro are available in both host and device (CUDA/HIP) code
	#if defined(__CUDACC__) || defined(__HIPCC__)
		#define _MSTD_HAS_CUDA	  1
		#define _MSTD_HOST_DEVICE __host__ __device__
	#else
		#define _MSTD_HAS_CUDA 0
		#define _MSTD_HOST_DEVICE
	#endif
	#pragma endregion

	#pragma region VERSION_DEPENDENT
	#define _MSTD_CONSTEXPR17 constexpr

	#if _MSTD_HAS_CXX20
		#define _MSTD_TYPENAME17
		#define _MSTD_INLINE17
		#define _MSTD_CONSTEXPR20					  constexpr
		#define _MSTD_RETURN_VALUE_IF(condition, ...) __VA_ARGS__
		#define _MSTD_REQUIRES(condition)			  requires (condition)
		#define _MSTD_ENABLE_IF_TEMPLATE(class_name, condition) \
			template<class class_name>                          \
			requires (condition)
	#else
		#define _MSTD_TYPENAME17 typename
		#define _MSTD_INLINE17	 inline
		#define _MSTD_CONSTEXPR20
		#define _MSTD_RETURN_VALUE_IF(condition, ...) typename std::enable_if_t<(condition), __VA_ARGS__>
		#define _MSTD_REQUIRES(condition)
		#define _MSTD_ENABLE_IF_TEMPLATE(class_name, condition)                    \
			template<class class_name, std::enable_if_t<(condition), bool> = true>
	#endif

	#if _MSTD_HAS_CXX23
		#define _MSTD_CONSTEXPR23 constexpr
	#else
		#define _MSTD_CONSTEXPR23
	#endif
	#pragma endregion

#endif
