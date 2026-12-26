/*
 * mstd - Maipa's Standard Library
 *
 * Licensed under the BSD 3-Clause License with Attribution Requirement.
 * See the LICENSE file for details: https://github.com/MAIPA01/mstd/blob/main/LICENSE
 *
 * Copyright (c) 2025, Patryk Antosik (MAIPA01)
 */

#pragma once
#ifndef _MSTD_MANAGEMENT_TYPES_HPP_
#define _MSTD_MANAGEMENT_TYPES_HPP_

#include <mstd/config.hpp>

#include <mstd/management_utils.hpp>

/**
 * @defgroup mstd_management_types management_types
 * @ingroup mstd_management
 * @brief Type traits, compile-time checks and forward declarations (<mstd/management_types.hpp>).
 * @{
 */
namespace mstd {
#pragma region ARE_ALL
	/// @brief True if Test<T>::value is true for all types.
	template<template<class> class Test, class... Ts>
	inline constexpr bool are_all_v = (Test<Ts>::value && ...);
#pragma endregion

#pragma region INDEX_SEQUENCE_FROM_TO

	/// @brief Index sequence with Start added to every index (used only in decltype).
	template<size_t Start, size_t... Indices>
	_MSTD_CONSTEXPR20 std::index_sequence<(Start + Indices)...> shift_index_sequence(const std::index_sequence<Indices...>&) {
		return {};
	}

	/// @brief Index sequence Start, ..., End - 1.
	template<size_t Start, size_t End>
	using make_index_sequence_from_to = decltype(shift_index_sequence<Start>(std::make_index_sequence<End - Start>()));

	/// @brief Index sequence of Size indexes from Start.
	template<size_t Start, size_t Size>
	using make_index_sequence_from = decltype(shift_index_sequence<Start>(std::make_index_sequence<Size>()));

	/// @brief Index sequence for the types starting from Start.
	template<size_t Start, class... Ts>
	using make_index_sequence_for_from = decltype(shift_index_sequence<Start>(std::index_sequence_for<Ts...>()));
#pragma endregion

#pragma region UNIVERSAL_CHECKS

	/// @brief True if Check<T>::value is true for all types.
	template<template<class> class Check, class... Ts>
	struct all_check : std::bool_constant<(Check<Ts>::value && ...)> {};
	/// @brief Value of all_check.
	template<template<class> class Check, class... Ts>
	inline constexpr bool all_check_v = all_check<Check, Ts...>::value;

	/// @brief True if Check<T>::value is true for any type.
	template<template<class> class Check, class... Ts>
	struct any_check : std::bool_constant<(Check<Ts>::value || ...)> {};
	/// @brief Value of any_check.
	template<template<class> class Check, class... Ts>
	inline constexpr bool any_check_v = any_check<Check, Ts...>::value;
#pragma endregion

#pragma region NUMERIC_TYPES

	/// @brief True for signed integers.
	template<class T>
	inline constexpr bool is_signed_integral_v = std::is_integral_v<T> && std::is_signed_v<T>;

	/// @brief Checks if T is a signed integer.
	template<class T>
	struct is_signed_integral : std::bool_constant<is_signed_integral_v<T> > {};
	/// @brief True for unsigned integers.
	template<class T>
	inline constexpr bool is_unsigned_integral_v = std::is_integral_v<T> && std::is_unsigned_v<T>;

	/// @brief Checks if T is an unsigned integer.
	template<class T>
	struct is_unsigned_integral : std::bool_constant<is_unsigned_integral_v<T> > {};

	/// @brief Checks if all types are arithmetic.
	template<class... Ns>
	struct are_arithmetic : all_check<std::is_arithmetic, Ns...> {};
	/// @brief Value of are_arithmetic.
	template<class... Ns>
	inline constexpr bool are_arithmetic_v = are_arithmetic<Ns...>::value;

	/// @brief Checks if all types are signed.
	template<class... Ns>
	struct are_signed : all_check<std::is_signed, Ns...> {};
	/// @brief Value of are_signed.
	template<class... Ns>
	inline constexpr bool are_signed_v = are_signed<Ns...>::value;

	/// @brief Checks if all types are unsigned.
	template<class... Ns>
	struct are_unsigned : all_check<std::is_unsigned, Ns...> {};
	/// @brief Value of are_unsigned.
	template<class... Ns>
	inline constexpr bool are_unsigned_v = are_unsigned<Ns...>::value;

	/// @brief Checks if all types are floating points.
	template<class... Ns>
	struct are_floating_points : all_check<std::is_floating_point, Ns...> {};
	/// @brief Value of are_floating_points.
	template<class... Ns>
	inline constexpr bool are_floating_points_v = are_floating_points<Ns...>::value;

	/// @brief Checks if all types are integers.
	template<class... Ns>
	struct are_integrals : all_check<std::is_integral, Ns...> {};
	/// @brief Value of are_integrals.
	template<class... Ns>
	inline constexpr bool are_integrals_v = are_integrals<Ns...>::value;

	/// @brief Checks if all types are signed integers.
	template<class... Ns>
	struct are_signed_integrals : all_check<is_signed_integral, Ns...> {};
	/// @brief Value of are_signed_integrals.
	template<class... Ns>
	inline constexpr bool are_signed_integrals_v = are_signed_integrals<Ns...>::value;

	/// @brief Checks if all types are unsigned integers.
	template<class... Ns>
	struct are_unsigned_integrals : all_check<is_unsigned_integral, Ns...> {};
	/// @brief Value of are_unsigned_integrals.
	template<class... Ns>
	inline constexpr bool are_unsigned_integrals_v = are_unsigned_integrals<Ns...>::value;

#if _MSTD_HAS_CXX20
	/// @brief Numeric concepts (C++20).
	/// @{
	template<class T> concept arithmetic		  = std::is_arithmetic_v<T>;
	template<class T> concept signed_arithmetic	  = std::is_signed_v<T>;
	template<class T> concept unsigned_arithmetic = std::is_unsigned_v<T>;
	template<class T> concept floating_point	  = std::is_floating_point_v<T>;
	template<class T> concept integral			  = std::is_integral_v<T>;
	template<class T> concept signed_integral	  = mstd::is_signed_integral_v<T>;
	template<class T> concept unsigned_integral	  = mstd::is_unsigned_integral_v<T>;
/// @}
#endif
#pragma endregion

#pragma region COMPARE_ARITHMETIC

	namespace utils {
		/// @brief Absolute value of A.
		template<auto A>
		struct abs_impl : std::conditional_t<std::is_unsigned_v<decltype(A)>, std::integral_constant<decltype(A), A>,
							std::integral_constant<decltype(A), (A > 0 ? A : -A)> > {};
	} // namespace utils

	/// @brief Absolute value of A at compile time.
	template<auto A>
	inline constexpr auto abs_v = utils::abs_impl<A>::value;

/// @brief True if A == B, floating points are compared with Eps (C++20, Clang 18, Apple Clang 17, default 1e-4).
#if _MSTD_HAS_FLOAT_TEMPLATE_ARGS
	template<auto A, auto B, auto Eps = 1e-4f, arithmetic AT = decltype(A), arithmetic BT = decltype(B),
	  floating_point EpsT = decltype(Eps)>
	inline constexpr bool is_eq_arithmetic_v =
	  (std::is_floating_point_v<AT> || std::is_floating_point_v<BT>) ? (abs_v<A - B> < Eps) : (A == B);
#else
	template<auto A, auto B, class AT = decltype(A), class BT = decltype(B),
	  std::enable_if_t<(std::is_arithmetic_v<AT> && std::is_arithmetic_v<BT>), bool> = true>
	inline constexpr bool is_eq_arithmetic_v = (A == B);
#endif

/// @brief Negation of is_eq_arithmetic_v.
#if _MSTD_HAS_FLOAT_TEMPLATE_ARGS
	template<auto A, auto B, auto Eps = 1e-4f, arithmetic AT = decltype(A), arithmetic BT = decltype(B),
	  floating_point EpsT = decltype(Eps)>
	inline constexpr bool is_neq_arithmetic_v = !is_eq_arithmetic_v<A, B, Eps>;
#else
	template<auto A, auto B, class AT = decltype(A), class BT = decltype(B),
	  std::enable_if_t<(std::is_arithmetic_v<AT> && std::is_arithmetic_v<BT>), bool> = true>
	inline constexpr bool is_neq_arithmetic_v = !is_eq_arithmetic_v<A, B>;
#endif

#pragma endregion

#pragma region LOGIC_EXPRESIONS

	/// @brief A == B.
	template<auto A, auto B>
	struct is_eq : std::bool_constant<(A == B)> {};

	/// @brief Value of is_eq.
	template<auto A, auto B>
	inline constexpr bool is_eq_v = is_eq<A, B>::value;

	/// @brief A != B.
	template<auto A, auto B>
	struct is_neq : std::bool_constant<(A != B)> {};

	/// @brief Value of is_neq.
	template<auto A, auto B>
	inline constexpr bool is_neq_v = is_neq<A, B>::value;

	/// @brief A > B.
	template<auto A, auto B>
	struct is_gt : std::bool_constant<(A > B)> {};

	/// @brief Value of is_gt.
	template<auto A, auto B>
	inline constexpr bool is_gt_v = is_gt<A, B>::value;

	/// @brief A >= B.
	template<auto A, auto B>
	struct is_gteq : std::bool_constant<(A >= B)> {};

	/// @brief Value of is_gteq.
	template<auto A, auto B>
	inline constexpr bool is_gteq_v = is_gteq<A, B>::value;

	/// @brief A < B.
	template<auto A, auto B>
	struct is_lt : std::bool_constant<(A < B)> {};

	/// @brief Value of is_lt.
	template<auto A, auto B>
	inline constexpr bool is_lt_v = is_lt<A, B>::value;

	/// @brief A <= B.
	template<auto A, auto B>
	struct is_lteq : std::bool_constant<(A <= B)> {};

	/// @brief Value of is_lteq.
	template<auto A, auto B>
	inline constexpr bool is_lteq_v = is_lteq<A, B>::value;
#pragma endregion

#pragma region IS_IN
	/// @brief True if Cmp<T, X> is true for any of the other types.
	template<template<class, class> class Cmp, class T, class U, class... Us>
	inline constexpr bool is_type_in_v = Cmp<T, U>::value || (Cmp<T, Us>::value || ...);

	/// @brief True if Cmp<A, X> is true for any of the other values.
	template<template<auto, auto> class Cmp, auto A, auto B, auto... Cs>
	inline constexpr bool is_value_in_v = Cmp<A, B>::value || (Cmp<A, Cs>::value || ...);

	/// @brief True if T is one of the other types.
	template<class T, class U, class... Us>
	inline constexpr bool is_same_type_in_v = is_type_in_v<std::is_same, T, U, Us...>;
	/// @brief True if A equals one of the other values.
	template<auto A, auto B, auto... Cs>
	inline constexpr bool is_eq_value_in_v = is_value_in_v<is_eq, A, B, Cs...>;
#pragma endregion

#pragma region IN_RANGE
	/// @brief True if Min <= A <= Max.
	template<auto A, auto Min, auto Max>
	inline constexpr bool is_in_range_v = (is_gteq_v<A, Min> && is_lteq_v<A, Max>);
#pragma endregion

#pragma region IS_BASED_ON
	/// @brief True if T is a specialization of the template U.
	template<class T, template<class...> class U>
	inline constexpr bool is_based_on_v = false;
	/// @brief Specialization for specializations of U.
	template<template<class...> class U, class... Vs>
	inline constexpr bool is_based_on_v<U<Vs...>, U> = true;
#pragma endregion

#pragma region UNIQUE_TYPES

	/// @brief List of types.
	template<class... Ts>
	struct types_holder {
		/// @brief Tuple of the types.
		using as_tuple					  = std::tuple<Ts...>;
		/// @brief Number of types.
		static constexpr size_t types_num = sizeof...(Ts);
	};

	namespace utils {
		/// @brief Removes repeated types (first argument: unique types found so far).
		template<class, class>
		struct unique_impl {};

		/// @brief First type is always unique.
		template<class T, class... Us>
		struct unique_impl<types_holder<>, types_holder<T, Us...> > : unique_impl<types_holder<T>, types_holder<Us...> > {};

		/// @brief Adds T if it was not found yet.
		template<class... Ts, class T, class... Us>
		struct unique_impl<types_holder<Ts...>, types_holder<T, Us...> >
			: std::conditional_t<is_same_type_in_v<T, Ts...>, unique_impl<types_holder<Ts...>, types_holder<Us...> >,
				unique_impl<types_holder<Ts..., T>, types_holder<Us...> > > {};

		/// @brief All types checked.
		template<class... Ts>
		struct unique_impl<types_holder<Ts...>, types_holder<> > {
			/// @brief Unique types.
			using type = types_holder<Ts...>;
		};
	} // namespace utils

	/// @brief types_holder of the types without repetitions (first occurrence order).
	template<class... Ts>
	using unique_types = typename utils::unique_impl<types_holder<>, types_holder<Ts...> >::type;
#pragma endregion

#pragma region IF

	namespace utils {
		/// @brief Value chosen by the condition (false case).
		template<bool, auto, auto FalseValue>
		struct if_impl {
			/// @brief Chosen value.
			static constexpr auto value = FalseValue;
		};

		/// @brief True case.
		template<auto TrueValue, auto FalseValue>
		struct if_impl<true, TrueValue, FalseValue> {
			/// @brief Chosen value.
			static constexpr auto value = TrueValue;
		};
	} // namespace utils

	/// @brief TrueValue if Condition is true, FalseValue otherwise.
	template<bool Condition, auto TrueValue, auto FalseValue>
	// NOLINTNEXTLINE(modernize-avoid-c-style-cast): false positive, there is no cast (template arguments of auto type)
	inline constexpr auto if_v = utils::if_impl<Condition, TrueValue, FalseValue>::value;
#pragma endregion

#pragma region ID_MANAGER
#if _MSTD_HAS_CXX20
	template<unsigned_integral IdT>
#else
	template<class IdT, std::enable_if_t<mstd::is_unsigned_integral_v<IdT>, bool> = true>
#endif
	class base_id_manager;

	/// @brief Id managers for size_t and fixed width ids.
	/// @{
	using id_manager   = base_id_manager<size_t>;
	using id8_manager  = base_id_manager<uint8_t>;
	using id16_manager = base_id_manager<uint16_t>;
	using id32_manager = base_id_manager<uint32_t>;
	using id64_manager = base_id_manager<uint64_t>;
/// @}
#pragma endregion

#pragma region FLAGS
#if _MSTD_HAS_CXX20
	template<class BitsEnum>
#else
	template<class BitsEnum, std::enable_if_t<std::is_enum_v<BitsEnum>, bool> = true>
#endif
	_MSTD_REQUIRES(std::is_enum_v<BitsEnum>)
	class flags;
#pragma endregion
} // namespace mstd

/// @}

#endif
