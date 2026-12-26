/*
 * mstd - Maipa's Standard Library
 *
 * Licensed under the BSD 3-Clause License with Attribution Requirement.
 * See the LICENSE file for details: https://github.com/MAIPA01/mstd/blob/main/LICENSE
 *
 * Copyright (c) 2025, Patryk Antosik (MAIPA01)
 */

#pragma once
#ifndef _MSTD_ASSERT_HPP_
#define _MSTD_ASSERT_HPP_

#include <mstd/config.hpp>

#include <mstd/assert_base.hpp>

/**
 * @defgroup mstd_management_assert assert
 * @ingroup mstd_management
 * @brief mstd_assert macro (<mstd/assert.hpp>).
 * @{
 */
#pragma region MSTD_ASSERT
/**
 * @brief Asserts that the expression is true: mstd_assert(expression[, format, args...]).
 *
 * If it is false, the message is written to stderr and debug builds (_DEBUG in MSVC, without NDEBUG in other compilers) stop
 * in the debugger. Disabled in release builds when MSTD_DISABLE_ASSERT_ON_RELEASE is defined.
 */
#if _MSTD_DEBUG_BUILD || !defined(MSTD_DISABLE_ASSERT_ON_RELEASE)
// NOLINTNEXTLINE
#define mstd_assert(...)				_MSTD_EXPAND(_MSTD_CAT(_MSTD_ASSERT_, _MSTD_IS_MANY(__VA_ARGS__))(__VA_ARGS__))
#define _MSTD_ASSERT_0(expression)		MSTD_STOP_ASSERT_BASE(expression, ::mstd::log_to_stderr)
#define _MSTD_ASSERT_1(expression, ...) MSTD_STOP_ASSERT_BASE(expression, ::mstd::log_to_stderr, __VA_ARGS__)
#else
// NOLINTNEXTLINE
#define mstd_assert(...) ((void)0)
#endif
#pragma endregion
/// @}
#endif
