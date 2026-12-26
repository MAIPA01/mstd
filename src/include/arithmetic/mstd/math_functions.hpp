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

/**
 * @defgroup mstd_arithmetic_math_functions math_functions
 * @ingroup mstd_arithmetic
 * @brief Scalar math helpers and device intrinsics (<mstd/math_functions.hpp>).
 * @{
 */
namespace mstd {
	/// @brief Pi as a value of type T.
	template<class T>
	inline constexpr T pi_v				   = static_cast<T>(3.141'592'653'589'793'238'462'643'383'279'502'884l);
	/// @brief Pi as double.
	inline constexpr double pi			   = pi_v<double>;

	/// @brief Default tolerance of floating point comparisons.
	inline constexpr float default_epsilon = 1e-4f;

	namespace utils {
		/// @brief Smaller of the values (device friendly std::min).
		template<class T>
		_MSTD_HOST_DEVICE constexpr T min(const T& a, const T& b) noexcept {
			return b < a ? b : a;
		}

		/// @brief Greater of the values (device friendly std::max).
		template<class T>
		_MSTD_HOST_DEVICE constexpr T max(const T& a, const T& b) noexcept {
			return a < b ? b : a;
		}

		/// @brief x clamped to [min_val, max_val] (device friendly std::clamp).
		template<class T>
		_MSTD_HOST_DEVICE constexpr T clamp(const T& x, const T& min_val, const T& max_val) noexcept {
			return x < min_val ? min_val : (max_val < x ? max_val : x);
		}

		/// @brief Sine and cosine of the same angle.
		template<class T>
		struct sin_cos_result {
			T sin; ///< sine
			T cos; ///< cosine
		};

		/// @brief Computes sine and cosine at once (sincosf/sincos in device code).
		template<class T>
		[[nodiscard]] _MSTD_HOST_DEVICE _MSTD_CONSTEXPR20 sin_cos_result<T> sin_cos(const T& radians) noexcept {
#if _MSTD_DEVICE_CODE
			sin_cos_result<T> res {};
				if constexpr (std::is_same_v<T, float>) {
					::sincosf(radians, &res.sin, &res.cos);
					return res;
				}
				else if constexpr (std::is_same_v<T, double>) {
					::sincos(radians, &res.sin, &res.cos);
					return res;
				}
#endif
			return { static_cast<T>(std::sin(radians)), static_cast<T>(std::cos(radians)) };
		}

		/// @brief Reciprocal square root (hardware rsqrtf/rsqrt in device code).
		template<class T>
		[[nodiscard]] _MSTD_HOST_DEVICE _MSTD_CONSTEXPR20 T rsqrt(const T& x) noexcept {
#if _MSTD_DEVICE_CODE
				if constexpr (std::is_same_v<T, float>) { return ::rsqrtf(x); }
				else if constexpr (std::is_same_v<T, double>) { return ::rsqrt(x); }
#endif
			return static_cast<T>(T(1) / std::sqrt(x));
		}

		/// @brief True if x < 0 (without warnings for unsigned types).
		template<class T>
		[[nodiscard]] _MSTD_HOST_DEVICE constexpr bool is_negative(const T x) noexcept {
				if constexpr (std::is_signed_v<T>) { return x < T(0); }
				else { return false; }
		}

		/// @brief Distance between integers.
		template<class T>
		[[nodiscard]] _MSTD_HOST_DEVICE constexpr uintmax_t distance(const T a, const T b) noexcept {
			return a < b ? static_cast<uintmax_t>(b) - static_cast<uintmax_t>(a) :
						   static_cast<uintmax_t>(a) - static_cast<uintmax_t>(b);
		}

		/// @brief Type of an angle: T for floating points, double for integers.
		template<class T>
		using angle_t = std::conditional_t<std::is_floating_point_v<T>, T, double>;
	} // namespace utils

/// @brief Sign of x: -1, 0 or 1.
#if _MSTD_HAS_CXX20
	template<arithmetic T>
#else
	template<class T, std::enable_if_t<std::is_arithmetic_v<T>, bool> = true>
#endif
	_MSTD_HOST_DEVICE constexpr T signum(const T& x) noexcept {
			if constexpr (std::is_signed_v<T>) { return static_cast<T>((T(0) < x) - (x < T(0))); }
			else { return static_cast<T>(T(0) != x); }
	}

/// @brief 0 if x < edge, 1 otherwise.
#if _MSTD_HAS_CXX20
	template<arithmetic T>
#else
	template<class T, std::enable_if_t<std::is_arithmetic_v<T>, bool> = true>
#endif
	_MSTD_HOST_DEVICE constexpr T step(const T& edge, const T& x) noexcept {
		return x < edge ? T(0) : T(1);
	}

/// @brief Maps input from [curr_start, curr_end] to [expected_start, expected_end]. Integers are rounded towards
/// expected_start, the product of the distances has to fit in 64 bits (always true for types up to 32 bits). If curr_start
/// equals curr_end, the result is expected_start for integers.
#if _MSTD_HAS_CXX20
	template<arithmetic T>
#else
	template<class T, std::enable_if_t<std::is_arithmetic_v<T>, bool> = true>
#endif
	_MSTD_HOST_DEVICE constexpr T remap(const T& input, const T& curr_start, const T& curr_end, const T& expected_start,
	  const T& expected_end) noexcept {
			if constexpr (std::is_integral_v<T>) {
					if (curr_start == curr_end) { return expected_start; }
				const uintmax_t moved = utils::distance(expected_start, expected_end) * utils::distance(curr_start, input) /
										utils::distance(curr_start, curr_end);
				const bool backwards  = ((expected_end < expected_start) != (input < curr_start)) != (curr_end < curr_start);
				const auto start	  = static_cast<uintmax_t>(expected_start);
				return static_cast<T>(backwards ? start - moved : start + moved);
			}
			else { return expected_start + (((expected_end - expected_start) / (curr_end - curr_start)) * (input - curr_start)); }
	}

/// @brief Degrees to radians (double for an integer).
#if _MSTD_HAS_CXX20
	template<arithmetic T>
#else
	template<class T, std::enable_if_t<std::is_arithmetic_v<T>, bool> = true>
#endif
	_MSTD_HOST_DEVICE constexpr utils::angle_t<T> deg_to_rad(const T& angle) noexcept {
		using result_type = utils::angle_t<T>;
		return static_cast<result_type>(angle) * (pi_v<result_type> / result_type(180));
	}

/// @brief Radians to degrees (double for an integer).
#if _MSTD_HAS_CXX20
	template<arithmetic T>
#else
	template<class T, std::enable_if_t<std::is_arithmetic_v<T>, bool> = true>
#endif
	_MSTD_HOST_DEVICE constexpr utils::angle_t<T> rad_to_deg(const T& rad) noexcept {
		using result_type = utils::angle_t<T>;
		return static_cast<result_type>(rad) * (result_type(180) / pi_v<result_type>);
	}

/// @brief Checks if |a - b| < epsilon (true also for equal infinities).
#if _MSTD_HAS_CXX20
	template<floating_point AT, floating_point BT, floating_point EpsT = float>
#else
	template<class AT, class BT, class EpsT = float, std::enable_if_t<mstd::are_floating_points_v<AT, BT, EpsT>, bool> = true>
#endif
	_MSTD_HOST_DEVICE constexpr bool epsilon_equal(const AT& a, const BT& b, const EpsT& epsilon = default_epsilon) noexcept {
		return a == b || (a < b ? b - a : a - b) < epsilon;
	}

/// @brief Equality with epsilon for floating points, exact for integers.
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
			// a negative number converted to unsigned can be equal to a positive one
			else {
				return utils::is_negative(a) == utils::is_negative(b) && static_cast<uintmax_t>(a) == static_cast<uintmax_t>(b);
			}
	}

/// @brief Negation of is_equal().
#if _MSTD_HAS_CXX20
	template<arithmetic AT, arithmetic BT, floating_point EpsT = float>
#else
	template<class AT, class BT, class EpsT = float,
	  std::enable_if_t<mstd::are_arithmetic_v<AT, BT> && std::is_floating_point_v<EpsT>, bool> = true>
#endif
	_MSTD_HOST_DEVICE constexpr bool is_not_equal(const AT& a, const BT& b, const EpsT& eps = default_epsilon) noexcept {
		return !is_equal(a, b, eps);
	}

/// @brief Clamps a to [0, 1] (__saturatef for float in device code).
#if _MSTD_HAS_CXX20
	template<arithmetic T>
#else
	template<class T, std::enable_if_t<std::is_arithmetic_v<T>, bool> = true>
#endif
	_MSTD_HOST_DEVICE constexpr T saturate(const T& a) noexcept {
#if _MSTD_DEVICE_CODE
			if constexpr (std::is_same_v<T, float>) { return ::__saturatef(a); }
#endif
		return utils::clamp(a, T(0), T(1));
	}

/// @brief Fractional part x - floor(x) (0 for integers).
#if _MSTD_HAS_CXX20
	template<arithmetic T>
#else
	template<class T, std::enable_if_t<std::is_arithmetic_v<T>, bool> = true>
#endif
	_MSTD_HOST_DEVICE _MSTD_CONSTEXPR23 T fract(const T& x) noexcept {
			if constexpr (std::is_floating_point_v<T>) { return x - std::floor(x); }
			else { return T(0); }
	}

	/// @brief Fast approximate 1 / sqrt(number) (Quake III algorithm, one Newton step).
	_MSTD_INLINE17 _MSTD_HOST_DEVICE _MSTD_CONSTEXPR20 float q_rsqrt(const float number) noexcept {
		constexpr uint32_t magic_number = 0x5F37'59DF;
#if _MSTD_DEVICE_CODE
		const float y = __uint_as_float(magic_number - (__float_as_uint(number) >> 1u));
#elif _MSTD_HAS_CXX20
		const auto y = std::bit_cast<float>(magic_number - (std::bit_cast<uint32_t>(number) >> 1u));
#else
		uint32_t i = 0;
		float y	   = 0.f;
		std::memcpy(&i, &number, sizeof(float));
		i = magic_number - (i >> 1u);
		std::memcpy(&y, &i, sizeof(float));
#endif
		return y * (1.5f - (number * 0.5f * y * y));
	}

	/// @brief Read-only data cache load (__ldg) in device code, a plain load on host.
	template<class T>
	[[nodiscard]] _MSTD_HOST_DEVICE T ldg(const T* ptr) noexcept {
#if _MSTD_DEVICE_CODE
			if constexpr (std::is_same_v<T, bool>) { return ::__ldg(reinterpret_cast<const unsigned char*>(ptr)) != 0; }
			else if constexpr (std::is_enum_v<T>) {
				return static_cast<T>(ldg(reinterpret_cast<const std::underlying_type_t<T>*>(ptr)));
			}
			else if constexpr (std::is_arithmetic_v<T>) { return ::__ldg(ptr); }
#endif
		return *ptr;
	}
} // namespace mstd

/// @}
#endif
