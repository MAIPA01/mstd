/*
 * mstd - Maipa's Standard Library
 *
 * Licensed under the BSD 3-Clause License with Attribution Requirement.
 * See the LICENSE file for details: https://github.com/MAIPA01/mstd/blob/main/LICENSE
 *
 * Copyright (c) 2025, Patryk Antosik (MAIPA01)
 */

#pragma once
#ifndef _MSTD_MATH_FUNCTIONS_HPP_
	#define _MSTD_MATH_FUNCTIONS_HPP_

	#include <mstd/config.hpp>

	#include <mstd/arithmetic_types.hpp>

namespace mstd {
	template<class T>
	inline constexpr T pi_v				   = static_cast<T>(3.141'592'653'589'793'238'462'643'383'279'502'884l);
	inline constexpr double pi			   = pi_v<double>;

	inline constexpr float default_epsilon = 1e-4f;

	namespace utils {
		template<class T>
		_MSTD_HOST_DEVICE constexpr T min(const T& a, const T& b) noexcept {
			return b < a ? b : a;
		}

		template<class T>
		_MSTD_HOST_DEVICE constexpr T max(const T& a, const T& b) noexcept {
			return a < b ? b : a;
		}

		template<class T>
		_MSTD_HOST_DEVICE constexpr T clamp(const T& x, const T& minVal, const T& maxVal) noexcept {
			return x < minVal ? minVal : (maxVal < x ? maxVal : x);
		}
	} // namespace utils

	#if _MSTD_HAS_CXX20
	template<arithmetic T>
	#else
	template<class T, std::enable_if_t<std::is_arithmetic_v<T>, bool> = true>
	#endif
	_MSTD_HOST_DEVICE constexpr T signum(const T& x) noexcept {
			if constexpr (std::is_signed_v<T>) { return static_cast<T>((T(0) < x) - (x < T(0))); }
			else { return static_cast<T>(T(0) != x); }
	}

	#if _MSTD_HAS_CXX20
	template<arithmetic T>
	#else
	template<class T, std::enable_if_t<std::is_arithmetic_v<T>, bool> = true>
	#endif
	_MSTD_HOST_DEVICE constexpr T step(const T& edge, const T& x) noexcept {
		return x < edge ? T(0) : T(1);
	}

	#if _MSTD_HAS_CXX20
	template<arithmetic T>
	#else
	template<class T, std::enable_if_t<std::is_arithmetic_v<T>, bool> = true>
	#endif
	_MSTD_HOST_DEVICE constexpr T remap(const T& input, const T& currStart, const T& currEnd, const T& expectedStart,
	  const T& expectedEnd) noexcept {
		return expectedStart + (((expectedEnd - expectedStart) / (currEnd - currStart)) * (input - currStart));
	}

	#if _MSTD_HAS_CXX20
	template<arithmetic T>
	#else
	template<class T, std::enable_if_t<std::is_arithmetic_v<T>, bool> = true>
	#endif
	_MSTD_HOST_DEVICE constexpr T deg_to_rad(const T& angle) noexcept {
		return angle * (pi_v<T> / T(180));
	}

	#if _MSTD_HAS_CXX20
	template<arithmetic T>
	#else
	template<class T, std::enable_if_t<std::is_arithmetic_v<T>, bool> = true>
	#endif
	_MSTD_HOST_DEVICE constexpr T rad_to_deg(const T& rad) noexcept {
		return rad * (T(180) / pi_v<T>);
	}

	#if _MSTD_HAS_CXX20
	template<floating_point AT, floating_point BT, floating_point EpsT = float>
	#else
	template<class AT, class BT, class EpsT = float, std::enable_if_t<mstd::are_floating_points_v<AT, BT, EpsT>, bool> = true>
	#endif
	_MSTD_HOST_DEVICE constexpr bool epsilon_equal(const AT& a, const BT& b, const EpsT& epsilon = default_epsilon) noexcept {
		return (a < b ? b - a : a - b) < epsilon;
	}

	#if _MSTD_HAS_CXX20
	template<arithmetic AT, arithmetic BT, floating_point EpsT = float>
	#else
	template<class AT, class BT, class EpsT = float,
	  std::enable_if_t<mstd::are_arithmetic_v<AT, BT> && std::is_floating_point_v<EpsT>, bool> = true>
	#endif
	_MSTD_HOST_DEVICE constexpr bool is_equal(const AT& a, const BT& b, const EpsT& eps = default_epsilon) noexcept {
			if constexpr (std::is_floating_point_v<AT> || std::is_floating_point_v<BT>) {
				using common_type = std::common_type_t<AT, BT, float>;
				return epsilon_equal(static_cast<common_type>(a), static_cast<common_type>(b), eps);
			}
			else { return a == b; }
	}

	#if _MSTD_HAS_CXX20
	template<arithmetic AT, arithmetic BT, floating_point EpsT = float>
	#else
	template<class AT, class BT, class EpsT = float,
	  std::enable_if_t<mstd::are_arithmetic_v<AT, BT> && std::is_floating_point_v<EpsT>, bool> = true>
	#endif
	_MSTD_HOST_DEVICE constexpr bool is_not_equal(const AT& a, const BT& b, const EpsT& eps = default_epsilon) noexcept {
		return !is_equal(a, b, eps);
	}

	#if _MSTD_HAS_CXX20
	template<arithmetic T>
	#else
	template<class T, std::enable_if_t<std::is_arithmetic_v<T>, bool> = true>
	#endif
	_MSTD_HOST_DEVICE constexpr T saturate(const T& a) noexcept {
		return utils::clamp(a, T(0), T(1));
	}

	#if _MSTD_HAS_CXX20
	template<arithmetic T>
	#else
	template<class T, std::enable_if_t<std::is_arithmetic_v<T>, bool> = true>
	#endif
	_MSTD_HOST_DEVICE _MSTD_CONSTEXPR23 T fract(const T& x) noexcept {
			if constexpr (std::is_floating_point_v<T>) { return x - std::floor(x); }
			else { return T(0); }
	}

	_MSTD_INLINE17 _MSTD_HOST_DEVICE _MSTD_CONSTEXPR20 float q_rsqrt(const float number) noexcept {
		constexpr uint32_t magic_number = 0x5F37'59DF;
	#ifdef __CUDA_ARCH__
		const float y = __uint_as_float(magic_number - (__float_as_uint(number) >> 1));
	#elif _MSTD_HAS_CXX20
		const auto y = std::bit_cast<float>(magic_number - (std::bit_cast<uint32_t>(number) >> 1));
	#else
		uint32_t i = 0;
		float y	   = 0.f;
		std::memcpy(&i, &number, sizeof(float));
		i = magic_number - (i >> 1);
		std::memcpy(&y, &i, sizeof(float));
	#endif
		return y * (1.5f - (number * 0.5f * y * y));
	}
} // namespace mstd
#endif
