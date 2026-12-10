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

namespace mstd {
	#if _MSTD_HAS_CXX20
	template<arithmetic T>
	#else
	template<class T, std::enable_if_t<std::is_arithmetic_v<T>, bool> >
	#endif
	class quat {
	public:
		using value_type = T;
		using vec_type	 = vec<3, T>;

		T s				 = T(0);
		vec_type v;

	#pragma region CONSTRUCTORS
		constexpr quat() noexcept = default;

		_MSTD_HOST_DEVICE constexpr quat(const T& scalarPart, const vec_type& vectorPart) noexcept
			: s(scalarPart), v(vectorPart) {}

		_MSTD_HOST_DEVICE constexpr quat(const T& scalarPart, const T& x, const T& y, const T& z) noexcept
			: s(scalarPart), v(x, y, z) {}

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

		[[nodiscard]] _MSTD_HOST_DEVICE static _MSTD_CONSTEXPR20 quat rotation(const vec_type& axis, const T& radians) noexcept {
			const T halfAngle = radians / T(2);
			quat q(static_cast<T>(std::cos(halfAngle)), axis.normalized() * static_cast<T>(std::sin(halfAngle)));
			return q.magnitude() != T(0) ? q.normalize() : q;
		}

		[[nodiscard]] _MSTD_HOST_DEVICE static _MSTD_CONSTEXPR20 quat from_euler_angles(const vec_type& eulerAngles) noexcept {
			return from_radians(vec_type(deg_to_rad(eulerAngles[0]), deg_to_rad(eulerAngles[1]), deg_to_rad(eulerAngles[2])));
		}

		// ZYX convention
		[[nodiscard]] _MSTD_HOST_DEVICE static _MSTD_CONSTEXPR20 quat from_radians(const vec_type& radians) noexcept {
			quat q = rotation(vec_type(T(0), T(0), T(1)), radians[2]) * rotation(vec_type(T(0), T(1), T(0)), radians[1]) *
					 rotation(vec_type(T(1), T(0), T(0)), radians[0]);
			return q.magnitude() != T(0) ? q.normalize() : q;
		}

	#pragma endregion // PREDEFINED_QUATERNIONS

	#pragma region QUATERNION_OPERATIONS

		[[nodiscard]] _MSTD_HOST_DEVICE _MSTD_CONSTEXPR20 T magnitude() const noexcept {
			return static_cast<T>(std::sqrt(scalar(*this)));
		}

		_MSTD_HOST_DEVICE _MSTD_CONSTEXPR20 quat& normalize() noexcept { return *this /= magnitude(); }

		[[nodiscard]] _MSTD_HOST_DEVICE _MSTD_CONSTEXPR20 quat normalized() const noexcept { return quat(*this).normalize(); }

		_MSTD_HOST_DEVICE _MSTD_CONSTEXPR20 quat& conjugate() noexcept {
			v *= T(-1);
			return *this;
		}

		[[nodiscard]] _MSTD_HOST_DEVICE _MSTD_CONSTEXPR20 quat conjugated() const noexcept { return quat(*this).conjugate(); }

		// q^-1 = conjugate(q) / |q|^2
		_MSTD_HOST_DEVICE _MSTD_CONSTEXPR20 quat& invert() noexcept { return conjugate() /= scalar(*this); }

		[[nodiscard]] _MSTD_HOST_DEVICE _MSTD_CONSTEXPR20 quat inverted() const noexcept { return quat(*this).invert(); }

		[[nodiscard]] _MSTD_HOST_DEVICE _MSTD_CONSTEXPR20 vec_type to_radians() const noexcept {
			const quat q	 = magnitude() != T(0) ? normalized() : *this;

			// roll (x-axis rotation)
			const T sinxCosp = T(2) * ((q.s * q.v[0]) + (q.v[1] * q.v[2]));
			const T cosxCosp = T(1) - (T(2) * ((q.v[0] * q.v[0]) + (q.v[1] * q.v[1])));

			// pitch (y-axis rotation)
			const T sinp	 = T(2) * ((q.s * q.v[1]) - (q.v[0] * q.v[2]));

			// yaw (z-axis rotation)
			const T sinzCosp = T(2) * ((q.s * q.v[2]) + (q.v[0] * q.v[1]));
			const T coszCosp = T(1) - (T(2) * ((q.v[1] * q.v[1]) + (q.v[2] * q.v[2])));

			return vec_type(static_cast<T>(std::atan2(sinxCosp, cosxCosp)),
			  static_cast<T>((T(2) * std::atan2(std::sqrt(T(1) + sinp), std::sqrt(T(1) - sinp))) - (pi_v<T> / T(2))),
			  static_cast<T>(std::atan2(sinzCosp, coszCosp)));
		}

		[[nodiscard]] _MSTD_HOST_DEVICE _MSTD_CONSTEXPR20 vec_type to_euler_angles() const noexcept {
			const vec_type res = to_radians();
			return vec_type(rad_to_deg(res[0]), rad_to_deg(res[1]), rad_to_deg(res[2]));
		}

		// dot product of quaternions
		[[nodiscard]] _MSTD_HOST_DEVICE _MSTD_CONSTEXPR20 T scalar(const quat& other) const noexcept {
			return (s * other.s) + v.dot(other.v);
		}

	#pragma endregion // QUATERNION_OPERATIONS

	#pragma region OPERATORS

		_MSTD_HOST_DEVICE _MSTD_CONSTEXPR20 quat& operator+=(const quat& other) noexcept {
			s += other.s;
			v += other.v;
			return *this;
		}

		_MSTD_HOST_DEVICE _MSTD_CONSTEXPR20 quat& operator-=(const quat& other) noexcept {
			s -= other.s;
			v -= other.v;
			return *this;
		}

		_MSTD_HOST_DEVICE _MSTD_CONSTEXPR20 quat& operator*=(const quat& other) noexcept {
			const T scalarPart = (s * other.s) - v.dot(other.v);
			v				   = (other.v * s) + (v * other.s) + v.cross(other.v);
			s				   = scalarPart;
			return *this;
		}

		// vector is treated as pure quaternion (0, vector)
		_MSTD_HOST_DEVICE _MSTD_CONSTEXPR20 quat& operator*=(const vec_type& other) noexcept {
			return *this *= quat(T(0), other);
		}

		_MSTD_HOST_DEVICE _MSTD_CONSTEXPR20 quat& operator*=(const T& other) noexcept {
			s *= other;
			v *= other;
			return *this;
		}

		_MSTD_HOST_DEVICE _MSTD_CONSTEXPR20 quat& operator/=(const quat& other) noexcept { return *this *= other.inverted(); }

		// division by zero leaves quaternion unchanged
		_MSTD_HOST_DEVICE _MSTD_CONSTEXPR20 quat& operator/=(const T& other) noexcept {
				if (other == T(0)) { return *this; }
			s /= other;
			v /= other;
			return *this;
		}

		[[nodiscard]] _MSTD_HOST_DEVICE _MSTD_CONSTEXPR20 quat operator+(const quat& other) const noexcept {
			return quat(*this) += other;
		}

		[[nodiscard]] _MSTD_HOST_DEVICE _MSTD_CONSTEXPR20 quat operator-(const quat& other) const noexcept {
			return quat(*this) -= other;
		}

		[[nodiscard]] _MSTD_HOST_DEVICE _MSTD_CONSTEXPR20 quat operator*(const quat& other) const noexcept {
			return quat(*this) *= other;
		}

		[[nodiscard]] _MSTD_HOST_DEVICE _MSTD_CONSTEXPR20 quat operator*(const vec_type& other) const noexcept {
			return quat(*this) *= other;
		}

		[[nodiscard]] friend _MSTD_HOST_DEVICE _MSTD_CONSTEXPR20 quat operator*(const vec_type& other,
		  const quat& quaternion) noexcept {
			return quat(T(0), other) * quaternion;
		}

		[[nodiscard]] _MSTD_HOST_DEVICE _MSTD_CONSTEXPR20 quat operator*(const T& other) const noexcept {
			return quat(*this) *= other;
		}

		[[nodiscard]] friend _MSTD_HOST_DEVICE _MSTD_CONSTEXPR20 quat operator*(const T& other, const quat& quaternion) noexcept {
			return quaternion * other;
		}

		[[nodiscard]] _MSTD_HOST_DEVICE _MSTD_CONSTEXPR20 quat operator/(const quat& other) const noexcept {
			return quat(*this) /= other;
		}

		[[nodiscard]] _MSTD_HOST_DEVICE _MSTD_CONSTEXPR20 quat operator/(const T& other) const noexcept {
			return quat(*this) /= other;
		}

		[[nodiscard]] _MSTD_HOST_DEVICE _MSTD_CONSTEXPR20 quat operator-() const noexcept { return *this * T(-1); }

		[[nodiscard]] _MSTD_HOST_DEVICE _MSTD_CONSTEXPR20 quat operator+() const noexcept { return *this; }

		_MSTD_HOST_DEVICE _MSTD_CONSTEXPR20 quat& operator--() noexcept {
			s -= T(1);
			--v;
			return *this;
		}

		_MSTD_HOST_DEVICE _MSTD_CONSTEXPR20 quat operator--(int) noexcept {
			const quat old = *this;
			--*this;
			return old;
		}

		_MSTD_HOST_DEVICE _MSTD_CONSTEXPR20 quat& operator++() noexcept {
			s += T(1);
			++v;
			return *this;
		}

		_MSTD_HOST_DEVICE _MSTD_CONSTEXPR20 quat operator++(int) noexcept {
			const quat old = *this;
			++*this;
			return old;
		}

		[[nodiscard]] _MSTD_HOST_DEVICE _MSTD_CONSTEXPR20 bool operator==(const quat& other) const noexcept {
			return s == other.s && v == other.v;
		}

		[[nodiscard]] _MSTD_HOST_DEVICE _MSTD_CONSTEXPR20 bool operator!=(const quat& other) const noexcept {
			return !(*this == other);
		}

		friend std::ostream& operator<<(std::ostream& str, const quat& quaternion) {
			return str << "(" << std::to_string(quaternion.s) << ", " << quaternion.v << ")";
		}

	#pragma endregion // OPERATORS
	};
} // namespace mstd
#endif
