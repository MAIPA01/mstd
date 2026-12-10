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
	#if defined(__has_builtin) && !defined(__CUDA_ARCH__) && !defined(_MSC_VER)
		#if __has_builtin(__builtin_add_overflow) && __has_builtin(__builtin_sub_overflow) && \
		  __has_builtin(__builtin_mul_overflow)
			#define _MSTD_HAS_BUILTIN_OVERFLOW 1
		#endif
	#endif

namespace mstd {
	namespace utils {
		// exact representation of any (<= 64 bit) integer: sign + magnitude
		struct wide_int {
			uintmax_t mag;
			bool neg;
		};

		template<class T>
		_MSTD_HOST_DEVICE constexpr wide_int to_wide(const T value) noexcept {
				if constexpr (std::is_signed_v<T>) {
						if (value < 0) {
							return { .mag = static_cast<uintmax_t>(0) - static_cast<uintmax_t>(value), .neg = true };
						}
				}
			return { .mag = static_cast<uintmax_t>(value), .neg = false };
		}

		// returns true when value does not fit into N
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

		_MSTD_HOST_DEVICE constexpr bool wide_add(const wide_int a, const wide_int b, wide_int& out) noexcept {
				if (a.neg == b.neg) {
					out = { .mag = a.mag + b.mag, .neg = a.neg };
					return out.mag < a.mag;
				}
			out =
			  a.mag >= b.mag ? wide_int { .mag = a.mag - b.mag, .neg = a.neg } : wide_int { .mag = b.mag - a.mag, .neg = b.neg };
			return false;
		}

	#ifdef __CUDA_ARCH__
		using widest_float = double; // long double is not supported in device code
	#else
		using widest_float = long double;
	#endif

		template<class N>
		_MSTD_HOST_DEVICE constexpr bool fp_overflow(const widest_float res, N& out) noexcept {
			using limits = std::numeric_limits<N>;
				if (res > static_cast<widest_float>(limits::max()) || res < static_cast<widest_float>(limits::lowest())) {
					return true;
				}
			out = static_cast<N>(res);
			return false;
		}

		template<class N, class Na, class Nb>
		inline constexpr bool use_builtin_v =
	#ifdef _MSTD_HAS_BUILTIN_OVERFLOW
		  !std::is_same_v<N, bool> && !std::is_same_v<Na, bool> && !std::is_same_v<Nb, bool>;
	#else
		  false;
	#endif
	} // namespace utils

	#if _MSTD_HAS_CXX20
	template<arithmetic N, arithmetic Na, arithmetic Nb>
	#else
	template<class N, class Na, class Nb, std::enable_if_t<are_arithmetic_v<N, Na, Nb>, bool> = true>
	#endif
	_MSTD_HOST_DEVICE constexpr bool add_overflow(const Na& a, const Nb& b, N& out) noexcept {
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

	#if _MSTD_HAS_CXX20
	template<arithmetic N, arithmetic Na, arithmetic Nb>
	#else
	template<class N, class Na, class Nb, std::enable_if_t<are_arithmetic_v<N, Na, Nb>, bool> = true>
	#endif
	_MSTD_HOST_DEVICE constexpr bool sub_overflow(const Na& a, const Nb& b, N& out) noexcept {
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

	#if _MSTD_HAS_CXX20
	template<arithmetic N, arithmetic Na, arithmetic Nb>
	#else
	template<class N, class Na, class Nb, std::enable_if_t<are_arithmetic_v<N, Na, Nb>, bool> = true>
	#endif
	_MSTD_HOST_DEVICE constexpr bool mul_overflow(const Na& a, const Nb& b, N& out) noexcept {
			if constexpr (!are_integrals_v<N, Na, Nb>) {
				return utils::fp_overflow(static_cast<utils::widest_float>(a) * static_cast<utils::widest_float>(b), out);
			}
	#ifdef _MSTD_HAS_BUILTIN_OVERFLOW
			else if constexpr (utils::use_builtin_v<N, Na, Nb>) { return __builtin_mul_overflow(a, b, &out); }
	#endif
			else {
				const utils::wide_int wa = utils::to_wide(a), wb = utils::to_wide(b);
					if (wa.mag != 0 && wb.mag > std::numeric_limits<uintmax_t>::max() / wa.mag) { return true; }
				return utils::from_wide(utils::wide_int { .mag = wa.mag * wb.mag, .neg = wa.neg != wb.neg }, out);
			}
	}

	// division by zero is not an overflow: out becomes the max (or min for negative a) value of N
	#if _MSTD_HAS_CXX20
	template<arithmetic N, arithmetic Na, arithmetic Nb>
	#else
	template<class N, class Na, class Nb, std::enable_if_t<are_arithmetic_v<N, Na, Nb>, bool> = true>
	#endif
	_MSTD_HOST_DEVICE constexpr bool div_overflow(const Na& a, const Nb& b, N& out) noexcept {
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
				return utils::from_wide(utils::wide_int { .mag = wa.mag / wb.mag, .neg = wa.neg != wb.neg }, out);
			}
	}
} // namespace mstd
#endif
