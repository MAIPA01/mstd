/*
 * mstd - Maipa's Standard Library
 *
 * Licensed under the BSD 3-Clause License with Attribution Requirement.
 * See the LICENSE file for details: https://github.com/MAIPA01/mstd/blob/main/LICENSE
 *
 * Copyright (c) 2025, Patryk Antosik (MAIPA01)
 *
 * Tested and fixed by Muppetsg2 (https://github.com/Muppetsg2)
 * Good reference site: https://www.tobynorris.com/work/prog/csharp/quatview/help/orientations_and_quaternions.htm
 */

#pragma once
#ifndef _MSTD_QUAT_HPP_
#define _MSTD_QUAT_HPP_

#include <mstd/config.hpp>

#include <mstd/vec.hpp>

/**
 * @defgroup mstd_arithmetic_quat quat
 * @ingroup mstd_arithmetic
 * @brief Quaternion (<mstd/quat.hpp>).
 * @{
 */
namespace mstd {
/**
 * @brief Quaternion s + v (scalar and vector part), usable in CUDA/HIP device code.
 * @tparam T type of values
 */
#if _MSTD_HAS_CXX20
	template<arithmetic T>
#else
	template<class T, std::enable_if_t<std::is_arithmetic_v<T>, bool>>
#endif
	class alignas(utils::vec_alignment<4, T>) quat {
	public:
		/// @brief Type of values.
		using value_type = T;
		/// @brief Type of the vector part.
		using vec_type	 = vec<3, T>;

		/// @brief Scalar part.
		T s				 = T(0);
		/// @brief Vector part.
		vec_type v;

#pragma region CONSTRUCTORS
		/// @brief Zero quaternion.
		constexpr quat() noexcept = default;

		/// @brief Quaternion from scalar and vector part.
		_MSTD_HOST_DEVICE constexpr quat(const T& scalar_part, const vec_type& vector_part) noexcept
			: s(scalar_part), v(vector_part) {}

		/// @brief Quaternion from scalar part and vector components.
		_MSTD_HOST_DEVICE constexpr quat(const T& scalar_part, const T& x, const T& y, const T& z) noexcept
			: s(scalar_part), v(x, y, z) {}

		/// @brief Quaternion converted from other value type.
#if _MSTD_HAS_CXX20
		template<arithmetic OT>
		requires (!std::is_same_v<OT, T>)
#else
		template<class OT, std::enable_if_t<(std::is_arithmetic_v<OT> && !std::is_same_v<OT, T>), bool> = true>
#endif
		_MSTD_HOST_DEVICE _MSTD_CONSTEXPR20 quat(const quat<OT>& other) noexcept : s(static_cast<T>(other.s)), v(other.v) {
		}

#pragma endregion // CONSTRUCTORS

#pragma region PREDEFINED_QUATERNIONS

		/// @brief Rotation around the axis by radians.
		[[nodiscard]] _MSTD_HOST_DEVICE static _MSTD_CONSTEXPR20 quat rotation(const vec_type& axis, const T& radians) noexcept {
			const auto [sin_a, cos_a] = utils::sin_cos(radians / T(2));
			quat q(cos_a, axis.normalized() * sin_a);
			return q.magnitude() != T(0) ? q.normalize() : q;
		}

		/// @brief Rotation from Euler angles in degrees (see from_radians()).
		[[nodiscard]] _MSTD_HOST_DEVICE static _MSTD_CONSTEXPR20 quat from_euler_angles(const vec_type& euler_angles) noexcept {
			return from_radians(vec_type(deg_to_rad(euler_angles[0]), deg_to_rad(euler_angles[1]), deg_to_rad(euler_angles[2])));
		}

		/// @brief Rotation from Euler angles in radians (ZYX convention).
		[[nodiscard]] _MSTD_HOST_DEVICE static _MSTD_CONSTEXPR20 quat from_radians(const vec_type& radians) noexcept {
			quat q = rotation(vec_type(T(0), T(0), T(1)), radians[2]) * rotation(vec_type(T(0), T(1), T(0)), radians[1]) *
					 rotation(vec_type(T(1), T(0), T(0)), radians[0]);
			return q.magnitude() != T(0) ? q.normalize() : q;
		}

#pragma endregion // PREDEFINED_QUATERNIONS

#pragma region QUATERNION_OPERATIONS

		/// @brief Length of the quaternion.
		[[nodiscard]] _MSTD_HOST_DEVICE _MSTD_CONSTEXPR20 T magnitude() const noexcept {
			return static_cast<T>(std::sqrt(scalar(*this)));
		}

		/// @brief Scales the quaternion to length one (zero quaternion stays unchanged).
		_MSTD_HOST_DEVICE _MSTD_CONSTEXPR20 quat& normalize() noexcept {
#if _MSTD_DEVICE_CODE
				if constexpr (std::is_floating_point_v<T>) {
					const T sq = scalar(*this);
					return sq == T(0) ? *this : (*this *= utils::rsqrt(sq));
				}
#endif
			return *this /= magnitude();
		}

		/// @brief Normalized copy.
		[[nodiscard]] _MSTD_HOST_DEVICE _MSTD_CONSTEXPR20 quat normalized() const noexcept { return quat(*this).normalize(); }

		/// @brief Negates the vector part.
		_MSTD_HOST_DEVICE _MSTD_CONSTEXPR20 quat& conjugate() noexcept {
			v *= T(-1);
			return *this;
		}

		/// @brief Conjugated copy.
		[[nodiscard]] _MSTD_HOST_DEVICE _MSTD_CONSTEXPR20 quat conjugated() const noexcept { return quat(*this).conjugate(); }

		/// @brief Inverts the quaternion: conjugate(q) / |q|^2.
		_MSTD_HOST_DEVICE _MSTD_CONSTEXPR20 quat& invert() noexcept { return conjugate() /= scalar(*this); }

		/// @brief Inverse quaternion.
		[[nodiscard]] _MSTD_HOST_DEVICE _MSTD_CONSTEXPR20 quat inverted() const noexcept { return quat(*this).invert(); }

		/// @brief Euler angles (roll, pitch, yaw) in radians. For the pitch of +-90 degrees (gimbal lock) many angles give the
		/// same rotation, the result has yaw 0.
		[[nodiscard]] _MSTD_HOST_DEVICE _MSTD_CONSTEXPR20 vec_type to_radians() const noexcept {
			const quat q = magnitude() != T(0) ? normalized() : *this;

			// pitch (y-axis rotation), rounding can give a sine outside of [-1, 1]
			const T sinp = utils::clamp(T(2) * ((q.s * q.v[1]) - (q.v[0] * q.v[2])), T(-1), T(1));
				if (T(1) - (sinp < T(0) ? -sinp : sinp) <= std::numeric_limits<T>::epsilon()) {
					const T half_pi = pi_v<T> / T(2);
					return vec_type(static_cast<T>(std::atan2(T(2) * q.s * q.v[0], (q.s * q.s) - (q.v[0] * q.v[0]))),
					  sinp < T(0) ? -half_pi : half_pi, T(0));
				}

			// roll (x-axis rotation)
			const T sinx_cosp = T(2) * ((q.s * q.v[0]) + (q.v[1] * q.v[2]));
			const T cosx_cosp = T(1) - (T(2) * ((q.v[0] * q.v[0]) + (q.v[1] * q.v[1])));

			// yaw (z-axis rotation)
			const T sinz_cosp = T(2) * ((q.s * q.v[2]) + (q.v[0] * q.v[1]));
			const T cosz_cosp = T(1) - (T(2) * ((q.v[1] * q.v[1]) + (q.v[2] * q.v[2])));

			return vec_type(static_cast<T>(std::atan2(sinx_cosp, cosx_cosp)),
			  static_cast<T>((T(2) * std::atan2(std::sqrt(T(1) + sinp), std::sqrt(T(1) - sinp))) - (pi_v<T> / T(2))),
			  static_cast<T>(std::atan2(sinz_cosp, cosz_cosp)));
		}

		/// @brief Euler angles (roll, pitch, yaw) in degrees (see to_radians()).
		[[nodiscard]] _MSTD_HOST_DEVICE _MSTD_CONSTEXPR20 vec_type to_euler_angles() const noexcept {
			const vec_type res = to_radians();
			return vec_type(rad_to_deg(res[0]), rad_to_deg(res[1]), rad_to_deg(res[2]));
		}

		/// @brief Dot product of quaternions.
		[[nodiscard]] _MSTD_HOST_DEVICE _MSTD_CONSTEXPR20 T scalar(const quat& other) const noexcept {
			return (s * other.s) + v.dot(other.v);
		}

#pragma endregion // QUATERNION_OPERATIONS

#pragma region OPERATORS

		/// @brief Adds a quaternion.
		_MSTD_HOST_DEVICE _MSTD_CONSTEXPR20 quat& operator+=(const quat& other) noexcept {
			s += other.s;
			v += other.v;
			return *this;
		}

		/// @brief Subtracts a quaternion.
		_MSTD_HOST_DEVICE _MSTD_CONSTEXPR20 quat& operator-=(const quat& other) noexcept {
			s -= other.s;
			v -= other.v;
			return *this;
		}

		/// @brief Multiplies by a quaternion (Hamilton product).
		_MSTD_HOST_DEVICE _MSTD_CONSTEXPR20 quat& operator*=(const quat& other) noexcept {
			const T scalar_part = (s * other.s) - v.dot(other.v);
			v					= (other.v * s) + (v * other.s) + v.cross(other.v);
			s					= scalar_part;
			return *this;
		}

		/// @brief Multiplies by the pure quaternion (0, other).
		_MSTD_HOST_DEVICE _MSTD_CONSTEXPR20 quat& operator*=(const vec_type& other) noexcept {
			return *this *= quat(T(0), other);
		}

		/// @brief Multiplies by a scalar.
		_MSTD_HOST_DEVICE _MSTD_CONSTEXPR20 quat& operator*=(const T other) noexcept {
			s *= other;
			v *= other;
			return *this;
		}

		/// @brief Multiplies by the inverse of other.
		_MSTD_HOST_DEVICE _MSTD_CONSTEXPR20 quat& operator/=(const quat& other) noexcept { return *this *= other.inverted(); }

		/// @brief Divides by a scalar, division by zero leaves the quaternion unchanged.
		_MSTD_HOST_DEVICE _MSTD_CONSTEXPR20 quat& operator/=(const T other) noexcept {
				if (other == T(0)) { return *this; }
			s /= other;
			v /= other;
			return *this;
		}

		/// @brief Sum of quaternions.
		[[nodiscard]] _MSTD_HOST_DEVICE _MSTD_CONSTEXPR20 quat operator+(const quat& other) const noexcept {
			return quat(*this) += other;
		}

		/// @brief Difference of quaternions.
		[[nodiscard]] _MSTD_HOST_DEVICE _MSTD_CONSTEXPR20 quat operator-(const quat& other) const noexcept {
			return quat(*this) -= other;
		}

		/// @brief Hamilton product.
		[[nodiscard]] _MSTD_HOST_DEVICE _MSTD_CONSTEXPR20 quat operator*(const quat& other) const noexcept {
			return quat(*this) *= other;
		}

		/// @brief Product with the pure quaternion (0, other).
		[[nodiscard]] _MSTD_HOST_DEVICE _MSTD_CONSTEXPR20 quat operator*(const vec_type& other) const noexcept {
			return quat(*this) *= other;
		}

		/// @brief Product of the pure quaternion (0, other) and quaternion.
		[[nodiscard]] friend _MSTD_HOST_DEVICE _MSTD_CONSTEXPR20 quat operator*(const vec_type& other,
		  const quat& quaternion) noexcept {
			return quat(T(0), other) * quaternion;
		}

		/// @brief Quaternion times scalar.
		[[nodiscard]] _MSTD_HOST_DEVICE _MSTD_CONSTEXPR20 quat operator*(const T& other) const noexcept {
			return quat(*this) *= other;
		}

		/// @brief Scalar times quaternion.
		[[nodiscard]] friend _MSTD_HOST_DEVICE _MSTD_CONSTEXPR20 quat operator*(const T& other, const quat& quaternion) noexcept {
			return quaternion * other;
		}

		/// @brief Product with the inverse of other.
		[[nodiscard]] _MSTD_HOST_DEVICE _MSTD_CONSTEXPR20 quat operator/(const quat& other) const noexcept {
			return quat(*this) /= other;
		}

		/// @brief Quaternion divided by a scalar (see operator/=).
		[[nodiscard]] _MSTD_HOST_DEVICE _MSTD_CONSTEXPR20 quat operator/(const T& other) const noexcept {
			return quat(*this) /= other;
		}

		/// @brief Negated quaternion.
		[[nodiscard]] _MSTD_HOST_DEVICE _MSTD_CONSTEXPR20 quat operator-() const noexcept { return *this * T(-1); }

		/// @brief Copy of the quaternion.
		[[nodiscard]] _MSTD_HOST_DEVICE _MSTD_CONSTEXPR20 quat operator+() const noexcept { return *this; }

		/// @brief Subtracts one from every value.
		_MSTD_HOST_DEVICE _MSTD_CONSTEXPR20 quat& operator--() noexcept {
			s -= T(1);
			--v;
			return *this;
		}

		/// @brief Subtracts one from every value, returns the previous value.
		_MSTD_HOST_DEVICE _MSTD_CONSTEXPR20 quat operator--(int) noexcept {
			const quat old = *this;
			--*this;
			return old;
		}

		/// @brief Adds one to every value.
		_MSTD_HOST_DEVICE _MSTD_CONSTEXPR20 quat& operator++() noexcept {
			s += T(1);
			++v;
			return *this;
		}

		/// @brief Adds one to every value, returns the previous value.
		_MSTD_HOST_DEVICE _MSTD_CONSTEXPR20 quat operator++(int) noexcept {
			const quat old = *this;
			++*this;
			return old;
		}

		/// @brief Exact comparison.
		[[nodiscard]] _MSTD_HOST_DEVICE _MSTD_CONSTEXPR20 bool operator==(const quat& other) const noexcept {
			return s == other.s && v == other.v;
		}

		/// @brief Negation of operator==.
		[[nodiscard]] _MSTD_HOST_DEVICE _MSTD_CONSTEXPR20 bool operator!=(const quat& other) const noexcept {
			return !(*this == other);
		}

		/// @brief Writes the quaternion as (s, [x, y, z]), numbers have the format of the stream.
		friend std::ostream& operator<<(std::ostream& str, const quat& quaternion) {
			return str << "(" << static_cast<utils::format_value_t<T>>(quaternion.s) << ", " << quaternion.v << ")";
		}

#pragma endregion // OPERATORS
	};

	/// @brief Loads a quaternion through the read-only data cache in device code (see mstd::ldg).
	template<class T>
	[[nodiscard]] _MSTD_HOST_DEVICE quat<T> ldg(const quat<T>* ptr) noexcept {
		return quat<T>(ldg(&ptr->s), ldg(&ptr->v));
	}
} // namespace mstd

/// @}

// in a module purview (see the .mpp files) they are defined by the module unit
#ifndef _MSTD_SPECIALIZATIONS_IN_MODULE_PURVIEW
#include <mstd/quat_specializations.hpp>
#endif
#endif
