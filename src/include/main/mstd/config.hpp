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

/**
 * @defgroup mstd_main_config config
 * @ingroup mstd_main
 * @brief Version, standard detection and configuration macros (<mstd/config.hpp>).
 * @{
 */
#pragma region VERSION
/// @brief Version of mstd (major, minor, patch).
/// @{
#define MSTD_VERSION_MAJOR 3
#define MSTD_VERSION_MINOR 0
#define MSTD_VERSION_PATCH 0
/// @}

#define _MSTD_STRINGIFY_HELPER(x) #x

#define _MSTD_VERSION_TO_STRING(major, minor, patch)                                                  \
	_MSTD_STRINGIFY_HELPER(major) "." _MSTD_STRINGIFY_HELPER(minor) "." _MSTD_STRINGIFY_HELPER(patch)
#define _MSTD_VERSION_TO_INT(major, minor, patch) (((major) * 10'000) + ((minor) * 100) + (patch))

/// @brief Version as "major.minor.patch".
#define MSTD_VERSION_STRING _MSTD_VERSION_TO_STRING(MSTD_VERSION_MAJOR, MSTD_VERSION_MINOR, MSTD_VERSION_PATCH)
/// @brief Version as major * 10000 + minor * 100 + patch.
#define MSTD_VERSION_INT _MSTD_VERSION_TO_INT(MSTD_VERSION_MAJOR, MSTD_VERSION_MINOR, MSTD_VERSION_PATCH)
/// @brief Same as MSTD_VERSION_STRING.
#define MSTD_VERSION MSTD_VERSION_STRING
#pragma endregion

#pragma region LAST_UPDATE
/// @brief Date of the last update (day, month, year).
/// @{
#define MSTD_LAST_UPDATE_DAY   26
#define MSTD_LAST_UPDATE_MONTH 12
#define MSTD_LAST_UPDATE_YEAR  2026
/// @}

#define _MSTD_LAST_UPDATE_DATE_HELPER(day, month, year)                                            \
	_MSTD_STRINGIFY_HELPER(day) "." _MSTD_STRINGIFY_HELPER(month) "." _MSTD_STRINGIFY_HELPER(year)

/// @brief Date of the last update as "day.month.year".
#define MSTD_LAST_UPDATE_DATE _MSTD_LAST_UPDATE_DATE_HELPER(MSTD_LAST_UPDATE_DAY, MSTD_LAST_UPDATE_MONTH, MSTD_LAST_UPDATE_YEAR)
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

	// compilers implement C++26 gradually: every feature of it also needs its own check (__cpp_*)
	#if _MSTD_HAS_CXX23 && _MSTD_CPLUSPLUS > 202302L
		#define _MSTD_HAS_CXX26 1
	#else
		#define _MSTD_HAS_CXX26 0
	#endif

	// reflection of C++26 (GCC 16 with -std=c++26 -freflection)
	#if _MSTD_HAS_CXX26 && defined(__cpp_impl_reflection) && defined(__cpp_lib_reflection) && \
	  defined(__cpp_expansion_statements)
		#define _MSTD_HAS_REFLECTION 1
	#else
		#define _MSTD_HAS_REFLECTION 0
	#endif

	// pack indexing Ts...[I] (C++26, GCC 15 and Clang 19), Clang also has it in older modes as an extension
	#if _MSTD_HAS_CXX26 && defined(__cpp_pack_indexing) && __cpp_pack_indexing >= 202311L
		#define _MSTD_HAS_PACK_INDEXING 1
	#else
		#define _MSTD_HAS_PACK_INDEXING 0
	#endif

	// static_assert with a message computed at compile time (C++26, GCC 14 and Clang 17)
#if _MSTD_HAS_CXX26 && defined(__cpp_static_assert) && __cpp_static_assert >= 202306L
#define _MSTD_HAS_STATIC_ASSERT_MESSAGE 1
#else
#define _MSTD_HAS_STATIC_ASSERT_MESSAGE 0
#endif

// constexpr cast from void* (C++26, GCC 14 and Clang 17)
	#if _MSTD_HAS_CXX26 && defined(__cpp_constexpr) && __cpp_constexpr >= 202306L
		#define _MSTD_HAS_CONSTEXPR_VOID_CAST 1
	#else
		#define _MSTD_HAS_CONSTEXPR_VOID_CAST 0
	#endif

	#if defined(__cpp_lib_byteswap) && __cpp_lib_byteswap >= 202110L
		#define _MSTD_HAS_BYTESWAP 1
	#else
		#define _MSTD_HAS_BYTESWAP 0
	#endif

	// std::from_chars of floating points (GCC 11, MSVC 2019, not in libc++)
	#if defined(__cpp_lib_to_chars) && __cpp_lib_to_chars >= 201611L
		#define _MSTD_HAS_FLOAT_FROM_CHARS 1
	#else
		#define _MSTD_HAS_FLOAT_FROM_CHARS 0
	#endif

	// floating point template arguments (C++20, Clang 18 and Apple Clang 17), __cpp_nontype_template_args does not tell it
	#if _MSTD_HAS_CXX20 && \
	  (!defined(__clang__) || __clang_major__ >= 18 || (defined(__apple_build_version__) && __clang_major__ >= 17))
		#define _MSTD_HAS_FLOAT_TEMPLATE_ARGS 1
	#else
		#define _MSTD_HAS_FLOAT_TEMPLATE_ARGS 0
	#endif

	#if defined(__cpp_multidimensional_subscript) && __cpp_multidimensional_subscript >= 202110L
		#define _MSTD_HAS_MULTIDIMENSIONAL_SUBSCRIPT 1
	#else
		#define _MSTD_HAS_MULTIDIMENSIONAL_SUBSCRIPT 0
	#endif

	// traditional MSVC preprocessor (without /Zc:preprocessor): no __VA_OPT__, at most 127 macro parameters
	#if defined(_MSC_VER) && !defined(__clang__) && (!defined(_MSVC_TRADITIONAL) || _MSVC_TRADITIONAL)
		#define _MSTD_HAS_TRADITIONAL_PREPROCESSOR 1
	#else
		#define _MSTD_HAS_TRADITIONAL_PREPROCESSOR 0
	#endif

	// __VA_OPT__ (C++20, conforming preprocessor): variadic macros without the 128 element limit of C++17
	#if _MSTD_CPLUSPLUS >= 202002L && !_MSTD_HAS_TRADITIONAL_PREPROCESSOR
		#define _MSTD_HAS_VA_OPT 1
	#else
		#define _MSTD_HAS_VA_OPT 0
	#endif

	// heterogeneous lookup in std::unordered_map (transparent hash and key equal) is available since C++20
	#if defined(__cpp_lib_generic_unordered_lookup) && __cpp_lib_generic_unordered_lookup >= 201811L
		#define _MSTD_HAS_GENERIC_UNORDERED_LOOKUP 1
	#else
		#define _MSTD_HAS_GENERIC_UNORDERED_LOOKUP 0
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

#pragma region PREPROCESSOR
// helpers for variadic macros, without __VA_OPT__ in C++17 (ISO C++17, -Wpedantic) lists are limited to 128 elements
// _MSTD_EXPAND rescans __VA_ARGS__ so the traditional MSVC preprocessor splits it into separate arguments
#define _MSTD_EXPAND(...)	  __VA_ARGS__
#define _MSTD_CAT(a, b)		  _MSTD_CAT_I(a, b)
#define _MSTD_CAT_I(a, b)	  a##b
#define _MSTD_FIRST(...)	  _MSTD_EXPAND(_MSTD_FIRST_I(__VA_ARGS__, ~))
#define _MSTD_FIRST_I(x, ...) x
// clang-format off
	#if _MSTD_HAS_VA_OPT
		// 1 if there is more than one argument, 0 otherwise
		#define _MSTD_IS_MANY(...)		_MSTD_IS_MANY_I(__VA_ARGS__)
		#define _MSTD_IS_MANY_I(x, ...) _MSTD_FIRST_I(__VA_OPT__(1, ) 0, ~)
	#elif _MSTD_HAS_TRADITIONAL_PREPROCESSOR
		// up to 64 arguments (macros with more than 127 parameters are an error), FOR_EACH macros are not available here
		#define _MSTD_IS_MANY(...) _MSTD_EXPAND(_MSTD_ARG_64(__VA_ARGS__, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 0, ~))
		#define _MSTD_ARG_64(_1, _2, _3, _4, _5, _6, _7, _8, _9, _10, _11, _12, _13, _14, _15, _16, _17, _18, _19, _20, _21, _22, _23, _24, _25, _26, _27, _28, _29, _30, _31, _32, _33, _34, _35, _36, _37, _38, _39, _40, _41, _42, _43, _44, _45, _46, _47, _48, _49, _50, _51, _52, _53, _54, _55, _56, _57, _58, _59, _60, _61, _62, _63, _64, N, ...) N
	#else
		// number of arguments (1 for an empty list)
		#define _MSTD_NARGS(...)	  _MSTD_EXPAND(_MSTD_ARG_N(__VA_ARGS__, 128, 127, 126, 125, 124, 123, 122, 121, 120, 119, 118, 117, 116, 115, 114, 113, 112, 111, 110, 109, 108, 107, 106, 105, 104, 103, 102, 101, 100, 99, 98, 97, 96, 95, 94, 93, 92, 91, 90, 89, 88, 87, 86, 85, 84, 83, 82, 81, 80, 79, 78, 77, 76, 75, 74, 73, 72, 71, 70, 69, 68, 67, 66, 65, 64, 63, 62, 61, 60, 59, 58, 57, 56, 55, 54, 53, 52, 51, 50, 49, 48, 47, 46, 45, 44, 43, 42, 41, 40, 39, 38, 37, 36, 35, 34, 33, 32, 31, 30, 29, 28, 27, 26, 25, 24, 23, 22, 21, 20, 19, 18, 17, 16, 15, 14, 13, 12, 11, 10, 9, 8, 7, 6, 5, 4, 3, 2, 1, 0))
		// 1 if there is more than one argument, 0 otherwise
		#define _MSTD_IS_MANY(...)	  _MSTD_EXPAND(_MSTD_ARG_N(__VA_ARGS__, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 0, ~))
		#define _MSTD_ARG_N(_1, _2, _3, _4, _5, _6, _7, _8, _9, _10, _11, _12, _13, _14, _15, _16, _17, _18, _19, _20, _21, _22, _23, _24, _25, _26, _27, _28, _29, _30, _31, _32, _33, _34, _35, _36, _37, _38, _39, _40, _41, _42, _43, _44, _45, _46, _47, _48, _49, _50, _51, _52, _53, _54, _55, _56, _57, _58, _59, _60, _61, _62, _63, _64, _65, _66, _67, _68, _69, _70, _71, _72, _73, _74, _75, _76, _77, _78, _79, _80, _81, _82, _83, _84, _85, _86, _87, _88, _89, _90, _91, _92, _93, _94, _95, _96, _97, _98, _99, _100, _101, _102, _103, _104, _105, _106, _107, _108, _109, _110, _111, _112, _113, _114, _115, _116, _117, _118, _119, _120, _121, _122, _123, _124, _125, _126, _127, _128, N, ...) N
	#endif
// clang-format on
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

// 1 while compiling device code (CUDA or HIP device pass), enables device intrinsics
#if defined(__CUDA_ARCH__) || defined(__HIP_DEVICE_COMPILE__)
#define _MSTD_DEVICE_CODE 1
#else
#define _MSTD_DEVICE_CODE 0
#endif
#pragma endregion

#pragma region VERSION_DEPENDENT

#if _MSTD_HAS_CXX20
#define _MSTD_INLINE17
#define _MSTD_CONSTEXPR20					  constexpr
#define _MSTD_RETURN_VALUE_IF(condition, ...) __VA_ARGS__
#define _MSTD_REQUIRES(condition)			  requires (condition)
#define _MSTD_ENABLE_IF_TEMPLATE(class_name, condition) \
	template<class class_name>                          \
	requires (condition)
#else
#define _MSTD_INLINE17 inline
#define _MSTD_CONSTEXPR20
#define _MSTD_RETURN_VALUE_IF(condition, ...) typename std::enable_if_t<(condition), __VA_ARGS__>
#define _MSTD_REQUIRES(condition)
#define _MSTD_ENABLE_IF_TEMPLATE(class_name, condition) template<class class_name, std::enable_if_t<(condition), bool> = true>
#endif

#if _MSTD_HAS_CXX23
#define _MSTD_CONSTEXPR23 constexpr
#else
#define _MSTD_CONSTEXPR23
#endif

// constexpr when a pointer may be cast from void* in constant evaluation (C++26, GCC 14 and Clang 17): function_view
// of functors and member functions in constant expressions
#if _MSTD_HAS_CONSTEXPR_VOID_CAST
#define _MSTD_CONSTEXPR_VOID_CAST constexpr
#else
#define _MSTD_CONSTEXPR_VOID_CAST
#endif

// true while a _MSTD_CONSTEXPR_VOID_CAST function is constant evaluated (always false where it is not constexpr)
#if _MSTD_HAS_CONSTEXPR_VOID_CAST
#define _MSTD_IS_CONSTANT_EVALUATED_VOID_CAST() std::is_constant_evaluated()
#else
#define _MSTD_IS_CONSTANT_EVALUATED_VOID_CAST() false
#endif

/**
 * @brief Message of static_assert: the message computed at compile time (C++26, e.g. mstd::utils::static_message
 * with the wrong value) or the fixed text of older standards.
 * @param text string literal
 */
#if _MSTD_HAS_STATIC_ASSERT_MESSAGE
#define _MSTD_STATIC_ASSERT_MESSAGE(text, ...) __VA_ARGS__
#else
#define _MSTD_STATIC_ASSERT_MESSAGE(text, ...) text
#endif

// deleted function with a reason shown by the compiler (C++26, GCC 15 and Clang 19), Clang also defines
// __cpp_deleted_function in older modes, where the reason is a warning
#if _MSTD_HAS_CXX26 && defined(__cpp_deleted_function)
#define _MSTD_DELETE(reason) delete (reason)
#else
#define _MSTD_DELETE(reason) delete
#endif
#pragma endregion

#pragma region EXCEPTIONS
// cleanup after exceptions of other code (std::bad_alloc, copies of values), nothing without exceptions (-fno-exceptions)
#ifdef __cpp_exceptions
#define _MSTD_TRY		try
#define _MSTD_CATCH_ALL catch (...)
#define _MSTD_RETHROW	throw
#else
#define _MSTD_TRY		if constexpr (true)
#define _MSTD_CATCH_ALL else
#define _MSTD_RETHROW	((void)0)
#endif
#pragma endregion
/// @}

#endif
