/*
 * mstd - Maipa's Standard Library
 *
 * Licensed under the BSD 3-Clause License with Attribution Requirement.
 * See the LICENSE file for details: https://github.com/MAIPA01/mstd/blob/main/LICENSE
 *
 * Copyright (c) 2025, Patryk Antosik (MAIPA01)
 */

#pragma once
#ifndef _MSTD_FUNCTIONS_TYPES_HPP_
	#define _MSTD_FUNCTIONS_TYPES_HPP_

	#include <mstd/config.hpp>

	#include <mstd/functions_utils.hpp>

/**
 * @defgroup mstd_functions_types functions_types
 * @ingroup mstd_functions
 * @brief Function categories and aliases (<mstd/functions_types.hpp>).
 * @{
 */
namespace mstd {
	#pragma region FUNCTIONS_CHECKS
	/// @brief True if F is a free or member function (not a functor or std::function).
	template<class F>
	inline constexpr bool is_function_v =
	  is_callable_v<F> && (is_free_function_v<F> || is_member_function_v<F>) && !is_functor_v<F> && !is_std_function_v<F>;

	/// @brief True if F is a function returning void.
	template<class F>
	inline constexpr bool is_action_v = is_function_v<F> && std::is_void_v<function_return_t<F> >;

	/// @brief True if F is a function returning void without arguments.
	template<class F>
	inline constexpr bool is_method_v = is_action_v<F> && function_args_num_v<F> == 0;

	#if _MSTD_HAS_CXX20
	/// @brief Concepts of is_function_v, is_action_v and is_method_v (C++20).
	/// @{
	template<class F> concept func	 = is_function_v<F>;
	template<class F> concept action = is_action_v<F>;
	template<class F> concept method = is_method_v<F>;
	/// @}
	#endif
	#pragma endregion

	#pragma region CPP_FUNCTIONS
	/// @brief std::function matching F.
	template<class F>
	using func_t = as_std_function_t<F>;

	/// @brief std::function returning void.
	template<class... Args>
	using action_t = func_t<void(Args...)>;

	/// @brief std::function without arguments returning void.
	using method_t = action_t<>;
	#pragma endregion

	#pragma region C_FUNCTIONS

	namespace utils {
		/// @brief C function pointer type of F (member function pointer of C if C is not void).
		template<class, class, class = void>
		struct c_func_impl {};

		/// @brief Member function pointer of class C.
		template<class F, class C>
		struct c_func_impl<F, C, std::void_t<std::enable_if_t<is_function_v<F>, bool> > > {
			/// @brief Pointer type.
			using type = F C::*;
		};

		/// @brief Free function pointer.
		template<class F>
		struct c_func_impl<F, void, std::void_t<std::enable_if_t<is_function_v<F>, bool> > > {
			/// @brief Pointer type.
			using type = F*;
		};
	} // namespace utils

	/// @brief Free function pointer of F.
	template<class F>
	using c_func_t = typename utils::c_func_impl<F, void>::type;

	/// @brief Member function pointer of F in class C.
	template<class C, class F>
	using c_member_func_t = typename utils::c_func_impl<F, C>::type;

	/// @brief Free function pointer returning void.
	template<class... Args>
	using c_action_t = c_func_t<void(Args...)>;

	/// @brief Member function pointer returning void.
	template<class C, class... Args>
	using c_member_action_t = c_member_func_t<C, void(Args...)>;

	/// @brief Free function pointer without arguments returning void.
	using c_method_t		= c_action_t<>;

	/// @brief Member function pointer without arguments returning void.
	template<class C>
	using c_member_method_t = c_member_action_t<C>;
	#pragma endregion

} // namespace mstd

/// @}
#endif