/*
 * mstd - Maipa's Standard Library
 *
 * Licensed under the BSD 3-Clause License with Attribution Requirement.
 * See the LICENSE file for details: https://github.com/MAIPA01/mstd/blob/main/LICENSE
 *
 * Copyright (c) 2025, Patryk Antosik (MAIPA01)
 */

#pragma once
#ifndef _MSTD_OVERFLOW_OPERATIONS_HPP_
	#define _MSTD_OVERFLOW_OPERATIONS_HPP_

	#include <mstd/config.hpp>

	#include <mstd/arithmetic_types.hpp>

	// clang-cl would need __muloti4 from compiler-rt, which is not linked with MSVC runtime
	#if defined(__has_builtin) && !_MSTD_DEVICE_CODE && !defined(_MSC_VER)
		#if __has_builtin(__builtin_add_overflow) && __has_builtin(__builtin_sub_overflow) && \
		  __has_builtin(__builtin_mul_overflow)
			#define _MSTD_HAS_BUILTIN_OVERFLOW 1
		#endif
	#endif

/**
 * @defgroup mstd_arithmetic_overflow_operations overflow_operations
 * @ingroup mstd_arithmetic
 * @brief Arithmetic with overflow detection (<mstd/overflow_operations.hpp>).
 * @{
 */
namespace mstd {
	namespace utils {
		/// @brief Exact sign and magnitude representation of any (<= 64 bit) integer.
		struct wide_int {
			/// @brief Magnitude.
			uintmax_t mag;
			/// @brief True if negative.
			bool neg;
		};

		/// @brief Converts an integer to wide_int.
		template<class T>
		_MSTD_HOST_DEVICE constexpr wide_int to_wide(const T value) noexcept {
				if constexpr (std::is_signed_v<T>) {
						if (value < 0) { return { static_cast<uintmax_t>(0) - static_cast<uintmax_t>(value), true }; }
				}
			return { static_cast<uintmax_t>(value), false };
		}

		/// @brief Converts wide_int to N (wrapped), returns true if it does not fit.
		template<class N>
		_MSTD_HOST_DEVICE constexpr bool from_wide(const wide_int value, N& out) noexcept {
			using limits = std::numeric_limits<N>;
				if (!value.neg || value.mag == 0) {
						if (value.mag > static_cast<uintmax_t>(limits::max())) { return true; }
					out = static_cast<N>(value.mag);
					return false;
				}
				if constexpr (std::is_signed_v<N>) {
						if (value.mag - 1 > static_cast<uintmax_t>(limits::max())) { return true; }
					out = static_cast<N>(-static_cast<intmax_t>(value.mag - 1) - 1);
					return false;
				}
				else { return true; }
		}

		/// @brief Adds wide integers, returns true if the magnitude overflowed.
		_MSTD_HOST_DEVICE constexpr bool wide_add(const wide_int a, const wide_int b, wide_int& out) noexcept {
				if (a.neg == b.neg) {
					out = { a.mag + b.mag, a.neg };
					return out.mag < a.mag;
				}
			out = a.mag >= b.mag ? wide_int { a.mag - b.mag, a.neg } : wide_int { b.mag - a.mag, b.neg };
			return false;
		}

	/// @brief Most precise floating point type (double in device code).
	#if _MSTD_DEVICE_CODE
		using widest_float = double; // long double is not supported in device code
	#else
		using widest_float = long double;
	#endif

	// MSVC warns (C4756) about the conversion of constant results that overflow, even when it is never executed
	#if defined(_MSC_VER) && !defined(__clang__)
		#pragma warning(push)
		#pragma warning(disable : 4756)
	#endif
		/// @brief Stores res in out, returns true (and clamps) if it does not fit into N.
		template<class N>
		_MSTD_HOST_DEVICE constexpr bool fp_overflow(const widest_float res, N& out) noexcept {
			using limits = std::numeric_limits<N>;
				if (res > static_cast<widest_float>(limits::max()) || res < static_cast<widest_float>(limits::lowest())) {
					return true;
				}
			out = static_cast<N>(res);
			return false;
		}
	#if defined(_MSC_VER) && !defined(__clang__)
		#pragma warning(pop)
	#endif

		/// @brief True if __builtin_*_overflow can be used for the types.
		template<class N, class Na, class Nb>
		inline constexpr bool use_builtin_v =
	#ifdef _MSTD_HAS_BUILTIN_OVERFLOW
		  !std::is_same_v<N, bool> && !std::is_same_v<Na, bool> && !std::is_same_v<Nb, bool>;
	#else
		  false;
	#endif
	} // namespace utils

	/**
	 * @brief Computes a + b into out.
	 * @tparam N type of the result
	 * @param a,b operands
	 * @param out result (wrapped or clamped when overflow happened)
	 * @return true if the result does not fit into N
	 */
	#if _MSTD_HAS_CXX20
	template<arithmetic N, arithmetic Na, arithmetic Nb>
	#else
	template<class N, class Na, class Nb, std::enable_if_t<are_arithmetic_v<N, Na, Nb>, bool> = true>
	#endif
	_MSTD_HOST_DEVICE constexpr bool add_overflow(const Na a, const Nb b, N& out) noexcept {
			if constexpr (!are_integrals_v<N, Na, Nb>) {
				return utils::fp_overflow(static_cast<utils::widest_float>(a) + static_cast<utils::widest_float>(b), out);
			}
	#ifdef _MSTD_HAS_BUILTIN_OVERFLOW
			else if constexpr (utils::use_builtin_v<N, Na, Nb>) { return __builtin_add_overflow(a, b, &out); }
	#endif
			else {
				utils::wide_int res {};
				return utils::wide_add(utils::to_wide(a), utils::to_wide(b), res) || utils::from_wide(res, out);
			}
	}

	/**
	 * @brief Computes a - b into out.
	 * @tparam N type of the result
	 * @param a,b operands
	 * @param out result (wrapped or clamped when overflow happened)
	 * @return true if the result does not fit into N
	 */
	#if _MSTD_HAS_CXX20
	template<arithmetic N, arithmetic Na, arithmetic Nb>
	#else
	template<class N, class Na, class Nb, std::enable_if_t<are_arithmetic_v<N, Na, Nb>, bool> = true>
	#endif
	_MSTD_HOST_DEVICE constexpr bool sub_overflow(const Na a, const Nb b, N& out) noexcept {
			if constexpr (!are_integrals_v<N, Na, Nb>) {
				return utils::fp_overflow(static_cast<utils::widest_float>(a) - static_cast<utils::widest_float>(b), out);
			}
	#ifdef _MSTD_HAS_BUILTIN_OVERFLOW
			else if constexpr (utils::use_builtin_v<N, Na, Nb>) { return __builtin_sub_overflow(a, b, &out); }
	#endif
			else {
				utils::wide_int nb = utils::to_wide(b), res {};
				nb.neg			   = !nb.neg;
				return utils::wide_add(utils::to_wide(a), nb, res) || utils::from_wide(res, out);
			}
	}

	/**
	 * @brief Computes a * b into out.
	 * @tparam N type of the result
	 * @param a,b operands
	 * @param out result (wrapped or clamped when overflow happened)
	 * @return true if the result does not fit into N
	 */
	#if _MSTD_HAS_CXX20
	template<arithmetic N, arithmetic Na, arithmetic Nb>
	#else
	template<class N, class Na, class Nb, std::enable_if_t<are_arithmetic_v<N, Na, Nb>, bool> = true>
	#endif
	_MSTD_HOST_DEVICE constexpr bool mul_overflow(const Na a, const Nb b, N& out) noexcept {
			if constexpr (!are_integrals_v<N, Na, Nb>) {
				return utils::fp_overflow(static_cast<utils::widest_float>(a) * static_cast<utils::widest_float>(b), out);
			}
	#ifdef _MSTD_HAS_BUILTIN_OVERFLOW
			else if constexpr (utils::use_builtin_v<N, Na, Nb>) { return __builtin_mul_overflow(a, b, &out); }
	#endif
			else {
				const utils::wide_int wa = utils::to_wide(a), wb = utils::to_wide(b);
					if (wa.mag != 0 && wb.mag > std::numeric_limits<uintmax_t>::max() / wa.mag) { return true; }
				return utils::from_wide(utils::wide_int { wa.mag * wb.mag, wa.neg != wb.neg }, out);
			}
	}

	/**
	 * @brief Computes a / b into out, division by zero gives the max (min for negative a) value of N.
	 * @tparam N type of the result
	 * @param a,b operands
	 * @param out result (wrapped or clamped when overflow happened)
	 * @return true if the result does not fit into N
	 */
	#if _MSTD_HAS_CXX20
	template<arithmetic N, arithmetic Na, arithmetic Nb>
	#else
	template<class N, class Na, class Nb, std::enable_if_t<are_arithmetic_v<N, Na, Nb>, bool> = true>
	#endif
	_MSTD_HOST_DEVICE constexpr bool div_overflow(const Na a, const Nb b, N& out) noexcept {
		using limits = std::numeric_limits<N>;
			if (b == Nb(0)) {
				out = a < Na(0) ? limits::lowest() : limits::max();
				return false;
			}
			if constexpr (!are_integrals_v<N, Na, Nb>) {
				return utils::fp_overflow(static_cast<utils::widest_float>(a) / static_cast<utils::widest_float>(b), out);
			}
			else {
				const utils::wide_int wa = utils::to_wide(a), wb = utils::to_wide(b);
				return utils::from_wide(utils::wide_int { wa.mag / wb.mag, wa.neg != wb.neg }, out);
			}
	}
} // namespace mstd

/// @}
#endif
