/*
 * mstd - Maipa's Standard Library
 *
 * Licensed under the BSD 3-Clause License with Attribution Requirement.
 * See the LICENSE file for details: https://github.com/MAIPA01/mstd/blob/main/LICENSE
 *
 * Copyright (c) 2025, Patryk Antosik (MAIPA01)
 */

#pragma once
#ifndef _MSTD_IS_SAME_FUNCTION_HPP_
	#define _MSTD_IS_SAME_FUNCTION_HPP_

	#include <mstd/config.hpp>

	#include <mstd/functions_types.hpp>

/**
 * @defgroup mstd_functions_is_same_function is_same_function
 * @ingroup mstd_functions
 * @brief Comparison of function signatures (<mstd/is_same_function.hpp>).
 * @{
 */
namespace mstd {
	/// @brief Checks if Fa and Fb have the same signature (return and argument types).
	template<class, class, class = void>
	struct is_same_function : std::false_type {};

	/// @brief Specialization for the same function types.
	template<class F>
	struct is_same_function<F, F, std::void_t<std::enable_if_t<is_function_v<F> > > > : std::true_type {};

	/// @brief Specialization comparing matching std::function types.
	template<class Fa, class Fb>
	struct is_same_function<Fa, Fb, std::void_t<as_std_function_t<Fa>, as_std_function_t<Fb> > >
		: std::is_same<as_std_function_t<Fa>, as_std_function_t<Fb> > {};

	/// @brief Value of is_same_function.
	template<class Fa, class Fb>
	inline constexpr bool is_same_function_v = is_same_function<Fa, Fb>::value;

	#if _MSTD_HAS_CXX20
	/// @brief Concept of is_same_function_v (C++20).
	template<class Fa, class Fb> concept same_function_as = is_same_function_v<Fa, Fb>;
	#endif
} // namespace mstd

/// @}
#endif