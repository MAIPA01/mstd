/*
 * mstd - Maipa's Standard Library
 *
 * Licensed under the BSD 3-Clause License with Attribution Requirement.
 * See the LICENSE file for details: https://github.com/MAIPA01/mstd/blob/main/LICENSE
 *
 * Copyright (c) 2025, Patryk Antosik (MAIPA01)
 *
 * Tested and fixed by Muppetsg2 (https://github.com/Muppetsg2)
 */

#pragma once
#ifndef _MSTD_VEC_HPP_
	#define _MSTD_VEC_HPP_

	#include <mstd/config.hpp>

	#include <mstd/arithmetic_types.hpp>
	#include <mstd/math_functions.hpp>

	#pragma region VEC_MACROS
	// generates mutable and const accessor of the component with given index (if vector has it)
	#define _MSTD_VEC_COMPONENT(name, idx)                                                                                    \
		_MSTD_ENABLE_IF_TEMPLATE(Type = value_type, (N > (idx) && std::is_same_v<Type, value_type>))                          \
		_MSTD_HOST_DEVICE _MSTD_CONSTEXPR20 T& name() noexcept _MSTD_REQUIRES(N > (idx)) { return _values[idx]; }             \
		_MSTD_ENABLE_IF_TEMPLATE(Type = value_type, (N > (idx) && std::is_same_v<Type, value_type>))                          \
		_MSTD_HOST_DEVICE _MSTD_CONSTEXPR20 const T& name() const noexcept _MSTD_REQUIRES(N > (idx)) { return _values[idx]; }

	// generates compound (vec @= vec, vec @= scalar) and binary (vec @ vec, vec @ scalar) operators
	#define _MSTD_VEC_OPERATOR(op, compound_op)                                                              \
		_MSTD_HOST_DEVICE _MSTD_CONSTEXPR20 vec& operator compound_op(const vec& other) noexcept {           \
				for (size_t i = 0; i != N; ++i) { _values[i] compound_op other._values[i]; }                 \
			return *this;                                                                                    \
		}                                                                                                    \
		_MSTD_HOST_DEVICE _MSTD_CONSTEXPR20 vec& operator compound_op(const T& other) noexcept {             \
				for (size_t i = 0; i != N; ++i) { _values[i] compound_op other; }                            \
			return *this;                                                                                    \
		}                                                                                                    \
		[[nodiscard]] _MSTD_HOST_DEVICE _MSTD_CONSTEXPR20 vec operator op(const vec& other) const noexcept { \
			return vec(*this) compound_op other;                                                             \
		}                                                                                                    \
		[[nodiscard]] _MSTD_HOST_DEVICE _MSTD_CONSTEXPR20 vec operator op(const T& other) const noexcept {   \
			return vec(*this) compound_op other;                                                             \
		}

	// generates element-wise operation with in-place (name) and copying (copy_name) version
	#define _MSTD_VEC_ELEMENT_WISE(name, copy_name, params, args, expr)                \
		_MSTD_HOST_DEVICE _MSTD_CONSTEXPR20 vec& name params noexcept {                \
				for (size_t i = 0; i != N; ++i) { _values[i] = static_cast<T>(expr); } \
			return *this;                                                              \
		}                                                                              \
		_MSTD_HOST_DEVICE _MSTD_CONSTEXPR20 vec copy_name params const noexcept {      \
			vec res = *this;                                                           \
			return res.name args;                                                      \
		}
	#pragma endregion

namespace mstd {
	#if _MSTD_HAS_CXX20
	template<size_t N, arithmetic T>
	requires (N > 0)
	#else
	template<size_t N, class T, std::enable_if_t<(N > 0 && std::is_arithmetic_v<T>), bool> >
	#endif
	class vec {
	public:
		static constexpr size_t size = N;
		using value_type			 = T;

	private:
		T _values[N] = {};

		template<size_t ON, class OT>
		_MSTD_HOST_DEVICE _MSTD_CONSTEXPR20 void _copy_values_from(const OT* values) noexcept {
				for (size_t i = 0; i != (ON < N ? ON : N); ++i) { _values[i] = static_cast<T>(values[i]); }
		}

	public:
	#pragma region CONSTRUCTORS
		// vecN() - zero vector
		constexpr vec() noexcept = default;

		// vecN(x, y, ...) - not given values are zero
	#if _MSTD_HAS_CXX20
		template<arithmetic... Ts>
		requires (sizeof...(Ts) > 0 && sizeof...(Ts) <= N)
	#else
		template<class... Ts, std::enable_if_t<(sizeof...(Ts) > 0 && sizeof...(Ts) <= N && are_arithmetic_v<Ts...>), bool> = true>
	#endif
		_MSTD_HOST_DEVICE constexpr vec(const Ts&... values) noexcept : _values { static_cast<T>(values)... } {
		}

		// vecN(vecM, z, ...)
	#if _MSTD_HAS_CXX20
		template<size_t ON, arithmetic OT, arithmetic... Ts>
		requires (ON < N && sizeof...(Ts) > 0 && sizeof...(Ts) <= N - ON)
	#else
		template<size_t ON, class OT, class... Ts,
		  std::enable_if_t<(ON < N && sizeof...(Ts) > 0 && sizeof...(Ts) <= N - ON && are_arithmetic_v<OT, Ts...>), bool> = true>
	#endif
		_MSTD_HOST_DEVICE _MSTD_CONSTEXPR20 vec(const vec<ON, OT>& other, const Ts&... values) noexcept {
			_copy_values_from<ON>(other.data());
			size_t i = ON;
			((_values[i++] = static_cast<T>(values)), ...);
		}

		// vecN({ 1, 2 })
	#if _MSTD_HAS_CXX20
		template<size_t TN, arithmetic OT>
	#else
		template<size_t TN, class OT, std::enable_if_t<std::is_arithmetic_v<OT>, bool> = true>
	#endif
		_MSTD_HOST_DEVICE _MSTD_CONSTEXPR20 vec(const OT (&values)[TN]) noexcept {
			_copy_values_from<TN>(values);
		}

		// vecN(&table, size)
	#if _MSTD_HAS_CXX20
		template<arithmetic OT>
	#else
		template<class OT, std::enable_if_t<std::is_arithmetic_v<OT>, bool> = true>
	#endif
		_MSTD_HOST_DEVICE _MSTD_CONSTEXPR20 vec(const OT* values, const size_t count) noexcept {
				for (size_t i = 0; i != (count < N ? count : N); ++i) { _values[i] = static_cast<T>(values[i]); }
		}

		// vecN(vecM) - not copied values are zero
	#if _MSTD_HAS_CXX20
		template<size_t ON, arithmetic OT>
		requires (ON != N || !std::is_same_v<OT, T>)
	#else
		template<size_t ON, class OT, std::enable_if_t<(ON != N || !std::is_same_v<OT, T>), bool> = true>
	#endif
		_MSTD_HOST_DEVICE _MSTD_CONSTEXPR20 vec(const vec<ON, OT>& other) noexcept {
			_copy_values_from<ON>(other.data());
		}

		// vec3(a, b) - cross product of a and b
	#if _MSTD_HAS_CXX20
		template<arithmetic AT, arithmetic BT, size_t ON>
		requires (ON == 3 && N == 3)
	#else
		template<class AT, class BT, size_t ON, std::enable_if_t<(ON == 3 && N == 3), bool> = true>
	#endif
		_MSTD_HOST_DEVICE _MSTD_CONSTEXPR20 vec(const vec<ON, AT>& otherA, const vec<ON, BT>& otherB) noexcept
			: vec(vec<3, T>(otherA).cross(vec<3, T>(otherB))) {
		}

	#pragma endregion // CONSTRUCTORS

	#pragma region PREDEFINED

		[[nodiscard]] _MSTD_HOST_DEVICE static constexpr vec zero() noexcept { return vec(); }

		[[nodiscard]] _MSTD_HOST_DEVICE static _MSTD_CONSTEXPR20 vec one() noexcept { return fill(T(1)); }

		[[nodiscard]] _MSTD_HOST_DEVICE static _MSTD_CONSTEXPR20 vec fill(const T& value) noexcept {
			vec res;
				for (size_t i = 0; i != N; ++i) { res._values[i] = value; }
			return res;
		}

	#pragma endregion // PREDEFINED

	#pragma region PREDEFINED_CHECKS

		[[nodiscard]] _MSTD_HOST_DEVICE _MSTD_CONSTEXPR20 bool is_zero() const noexcept { return is_filled_with(T(0)); }

		[[nodiscard]] _MSTD_HOST_DEVICE _MSTD_CONSTEXPR20 bool is_one() const noexcept { return is_filled_with(T(1)); }

		[[nodiscard]] _MSTD_HOST_DEVICE _MSTD_CONSTEXPR20 bool is_filled_with(const T& value) const noexcept {
				for (size_t i = 0; i != N; ++i) {
						if (_values[i] != value) { return false; }
				}
			return true;
		}

		[[nodiscard]] _MSTD_HOST_DEVICE _MSTD_CONSTEXPR20 bool is_normalized() const noexcept { return is_equal(length(), T(1)); }

	#pragma endregion // PREDEFINED_CHECKS

	#pragma region VECTOR_GETTERS
		_MSTD_VEC_COMPONENT(x, 0)
		_MSTD_VEC_COMPONENT(r, 0)
		_MSTD_VEC_COMPONENT(y, 1)
		_MSTD_VEC_COMPONENT(g, 1)
		_MSTD_VEC_COMPONENT(z, 2)
		_MSTD_VEC_COMPONENT(b, 2)
		_MSTD_VEC_COMPONENT(w, 3)
		_MSTD_VEC_COMPONENT(a, 3)

		[[nodiscard]] _MSTD_HOST_DEVICE constexpr T* data() noexcept { return _values; }

		[[nodiscard]] _MSTD_HOST_DEVICE constexpr const T* data() const noexcept { return _values; }

	#pragma endregion // VECTOR_GETTERS

	#pragma region VECTOR_OPERATIONS

		[[nodiscard]] _MSTD_HOST_DEVICE _MSTD_CONSTEXPR20 T length() const noexcept {
			return static_cast<T>(std::sqrt(dot(*this)));
		}

		_MSTD_HOST_DEVICE _MSTD_CONSTEXPR20 vec& normalize() noexcept {
			const T len = length();
			return len == T(0) ? *this : (*this /= len);
		}

		[[nodiscard]] _MSTD_HOST_DEVICE _MSTD_CONSTEXPR20 vec normalized() const noexcept { return vec(*this).normalize(); }

		[[nodiscard]] _MSTD_HOST_DEVICE _MSTD_CONSTEXPR20 T dot(const vec& other) const noexcept {
			T res = T(0);
				for (size_t i = 0; i != N; ++i) { res += _values[i] * other._values[i]; }
			return res;
		}

		[[nodiscard]] _MSTD_HOST_DEVICE _MSTD_CONSTEXPR20 T angle_between(const vec& other) const noexcept {
			const T lengths = length() * other.length();
				if (lengths == T(0)) { return T(0); }
			return static_cast<T>(std::acos(utils::clamp(dot(other) / lengths, T(-1), T(1))));
		}

		_MSTD_HOST_DEVICE _MSTD_CONSTEXPR20 vec& reflect(const vec& normal) noexcept {
			return *this -= normal * (T(2) * dot(normal));
		}

		[[nodiscard]] _MSTD_HOST_DEVICE _MSTD_CONSTEXPR20 vec reflected(const vec& normal) const noexcept {
			return vec(*this).reflect(normal);
		}

		_MSTD_HOST_DEVICE _MSTD_CONSTEXPR20 vec& refract(const vec& normal, const T& eta) noexcept {
			return *this = refracted(normal, eta);
		}

		[[nodiscard]] _MSTD_HOST_DEVICE _MSTD_CONSTEXPR20 vec refracted(const vec& normal, const T& eta) const noexcept {
			const T cosTheta   = utils::min((-*this).dot(normal), T(1));
			const vec rOutPerp = (*this + normal * cosTheta) * eta;
			const T perpLen	   = rOutPerp.length();
			return rOutPerp - normal * static_cast<T>(std::sqrt(std::abs(T(1) - (perpLen * perpLen))));
		}

		// clang-format off
		_MSTD_VEC_ELEMENT_WISE(saturate, saturated, (), (), ::mstd::saturate(_values[i]))
		_MSTD_VEC_ELEMENT_WISE(fract, fracted, (), (), ::mstd::fract(_values[i]))
		_MSTD_VEC_ELEMENT_WISE(mod, modded, (const T& divisor), (divisor), _mod(_values[i], divisor))
		_MSTD_VEC_ELEMENT_WISE(mod, modded, (const vec& other), (other), _mod(_values[i], other._values[i]))
		_MSTD_VEC_ELEMENT_WISE(pow, powed, (const T& exponent), (exponent), std::pow(_values[i], exponent))
		_MSTD_VEC_ELEMENT_WISE(pow, powed, (const vec& other), (other), std::pow(_values[i], other._values[i]))
		_MSTD_VEC_ELEMENT_WISE(clamp, clamped, (const T& minVal, const T& maxVal), (minVal, maxVal),
			utils::clamp(_values[i], minVal, maxVal))
		_MSTD_VEC_ELEMENT_WISE(clamp, clamped, (const vec& minVal, const vec& maxVal), (minVal, maxVal),
			utils::clamp(_values[i], minVal._values[i], maxVal._values[i]))
		_MSTD_VEC_ELEMENT_WISE(step, stepped, (const T& edge), (edge), ::mstd::step(edge, _values[i]))
		_MSTD_VEC_ELEMENT_WISE(step, stepped, (const vec& edge), (edge), ::mstd::step(edge._values[i], _values[i]))
		// clang-format on

	#pragma region VECTOR_3_OPERATIONS
		_MSTD_ENABLE_IF_TEMPLATE(Type = value_type, (N == 3 && std::is_same_v<Type, value_type>))

		[[nodiscard]] _MSTD_HOST_DEVICE _MSTD_CONSTEXPR20 vec cross(const vec& other) const noexcept _MSTD_REQUIRES(N == 3) {
			return vec((_values[1] * other._values[2]) - (_values[2] * other._values[1]),
			  (_values[2] * other._values[0]) - (_values[0] * other._values[2]),
			  (_values[0] * other._values[1]) - (_values[1] * other._values[0]));
		}

		_MSTD_ENABLE_IF_TEMPLATE(Type = value_type, (N == 3 && std::is_same_v<Type, value_type>))

		_MSTD_HOST_DEVICE _MSTD_CONSTEXPR20 vec& rotate(const vec& axis, const T& radians) noexcept _MSTD_REQUIRES(N == 3) {
			const quat<T> q = quat<T>::rotation(axis, radians);
			return *this	= (q * quat<T>(T(0), *this) * q.inverted()).v;
		}

		_MSTD_ENABLE_IF_TEMPLATE(Type = value_type, (N == 3 && std::is_same_v<Type, value_type>))

		[[nodiscard]] _MSTD_HOST_DEVICE _MSTD_CONSTEXPR20 vec rotated(const vec& axis,
		  const T& radians) const noexcept _MSTD_REQUIRES(N == 3) {
			return vec(*this).rotate(axis, radians);
		}

	#pragma endregion // VECTOR_3_OPERATIONS
	#pragma endregion // VECTOR_OPERATIONS

	#pragma region OPERATORS
		_MSTD_VEC_OPERATOR(+, +=)
		_MSTD_VEC_OPERATOR(-, -=)
		_MSTD_VEC_OPERATOR(*, *=)

		// division by zero vector/scalar leaves vector unchanged
		_MSTD_HOST_DEVICE _MSTD_CONSTEXPR20 vec& operator/=(const vec& other) noexcept {
				if (other.is_zero()) { return *this; }
				for (size_t i = 0; i != N; ++i) { _values[i] /= other._values[i]; }
			return *this;
		}

		_MSTD_HOST_DEVICE _MSTD_CONSTEXPR20 vec& operator/=(const T& other) noexcept {
				if (other == T(0)) { return *this; }
				for (size_t i = 0; i != N; ++i) { _values[i] /= other; }
			return *this;
		}

		[[nodiscard]] _MSTD_HOST_DEVICE _MSTD_CONSTEXPR20 vec operator/(const vec& other) const noexcept {
			return vec(*this) /= other;
		}

		[[nodiscard]] _MSTD_HOST_DEVICE _MSTD_CONSTEXPR20 vec operator/(const T& other) const noexcept {
			return vec(*this) /= other;
		}

		[[nodiscard]] friend _MSTD_HOST_DEVICE _MSTD_CONSTEXPR20 vec operator*(const T& other, const vec& vector) noexcept {
			return vector * other;
		}

		[[nodiscard]] _MSTD_HOST_DEVICE _MSTD_CONSTEXPR20 vec operator+() const noexcept { return *this; }

		[[nodiscard]] _MSTD_HOST_DEVICE _MSTD_CONSTEXPR20 vec operator-() const noexcept { return *this * T(-1); }

		_MSTD_HOST_DEVICE _MSTD_CONSTEXPR20 vec& operator++() noexcept { return *this += T(1); }

		_MSTD_HOST_DEVICE _MSTD_CONSTEXPR20 vec operator++(int) noexcept {
			const vec old = *this;
			*this += T(1);
			return old;
		}

		_MSTD_HOST_DEVICE _MSTD_CONSTEXPR20 vec& operator--() noexcept { return *this -= T(1); }

		_MSTD_HOST_DEVICE _MSTD_CONSTEXPR20 vec operator--(int) noexcept {
			const vec old = *this;
			*this -= T(1);
			return old;
		}

		template<size_t ON>
		[[nodiscard]] _MSTD_HOST_DEVICE _MSTD_CONSTEXPR20 bool operator==(const vec<ON, T>& other) const noexcept {
				if constexpr (N != ON) { return false; }
				else {
						for (size_t i = 0; i != N; ++i) {
								if (_values[i] != other[i]) { return false; }
						}
					return true;
				}
		}

		template<size_t ON>
		[[nodiscard]] _MSTD_HOST_DEVICE _MSTD_CONSTEXPR20 bool operator!=(const vec<ON, T>& other) const noexcept {
			return !(*this == other);
		}

		[[nodiscard]] _MSTD_HOST_DEVICE constexpr operator const T*() const noexcept { return _values; }

		[[nodiscard]] _MSTD_HOST_DEVICE constexpr T& operator[](const size_t idx) noexcept { return _values[idx]; }

		[[nodiscard]] _MSTD_HOST_DEVICE constexpr const T& operator[](const size_t idx) const noexcept { return _values[idx]; }

		friend std::ostream& operator<<(std::ostream& str, const vec& vector) {
			str << "[";
				for (size_t i = 0; i != N; ++i) { str << (i == 0 ? "" : ", ") << std::to_string(vector[i]); }
			return str << "]";
		}

	#pragma endregion // OPERATORS

	private:
		[[nodiscard]] _MSTD_HOST_DEVICE static _MSTD_CONSTEXPR23 T _mod(const T& value, const T& divisor) noexcept {
				if constexpr (std::is_floating_point_v<T>) { return value - (divisor * std::floor(value / divisor)); }
				else { return value % divisor; }
		}
	};

	#undef _MSTD_VEC_COMPONENT
	#undef _MSTD_VEC_OPERATOR
	#undef _MSTD_VEC_ELEMENT_WISE

	#pragma region EXTRA_OPERATORS

	template<class T, size_t N>
	[[nodiscard]] _MSTD_HOST_DEVICE _MSTD_CONSTEXPR20 T length(const vec<N, T>& a) noexcept {
		return a.length();
	}

	template<class T, size_t N>
	[[nodiscard]] _MSTD_HOST_DEVICE _MSTD_CONSTEXPR20 vec<N, T> normalize(const vec<N, T>& a) noexcept {
		return a.normalized();
	}

	template<class T, size_t N>
	[[nodiscard]] _MSTD_HOST_DEVICE _MSTD_CONSTEXPR20 vec<N, T> max(const vec<N, T>& a, const vec<N, T>& b) noexcept {
		vec<N, T> res;
			for (size_t i = 0; i != N; ++i) { res[i] = utils::max(a[i], b[i]); }
		return res;
	}

	template<class T, size_t N>
	[[nodiscard]] _MSTD_HOST_DEVICE _MSTD_CONSTEXPR20 vec<N, T> min(const vec<N, T>& a, const vec<N, T>& b) noexcept {
		vec<N, T> res;
			for (size_t i = 0; i != N; ++i) { res[i] = utils::min(a[i], b[i]); }
		return res;
	}

	template<class T, size_t N>
	[[nodiscard]] _MSTD_HOST_DEVICE _MSTD_CONSTEXPR20 T dot(const vec<N, T>& a, const vec<N, T>& b) noexcept {
		return a.dot(b);
	}

	#if _MSTD_HAS_CXX20
	template<class T, size_t N>
	requires (N == 3)
	#else
	template<class T, size_t N, std::enable_if_t<(N == 3), bool> = true>
	#endif
	[[nodiscard]] _MSTD_HOST_DEVICE _MSTD_CONSTEXPR20 vec<N, T> cross(const vec<N, T>& a, const vec<N, T>& b) noexcept {
		return a.cross(b);
	}

	template<class T, size_t N>
	[[nodiscard]] _MSTD_HOST_DEVICE _MSTD_CONSTEXPR20 T angle_between(const vec<N, T>& a, const vec<N, T>& b) noexcept {
		return a.angle_between(b);
	}

	template<class T, size_t N>
	[[nodiscard]] _MSTD_HOST_DEVICE _MSTD_CONSTEXPR20 vec<N, T> reflect(const vec<N, T>& dir, const vec<N, T>& normal) noexcept {
		return dir.reflected(normal);
	}

	template<class T, size_t N>
	[[nodiscard]] _MSTD_HOST_DEVICE _MSTD_CONSTEXPR20 vec<N, T> refract(const vec<N, T>& dir, const vec<N, T>& normal,
	  const T& eta) noexcept {
		return dir.refracted(normal, eta);
	}

	template<class T, size_t N>
	[[nodiscard]] _MSTD_HOST_DEVICE _MSTD_CONSTEXPR20 vec<N, T> saturate(const vec<N, T>& a) noexcept {
		return a.saturated();
	}

	template<class T, size_t N>
	[[nodiscard]] _MSTD_HOST_DEVICE _MSTD_CONSTEXPR20 vec<N, T> fract(const vec<N, T>& a) noexcept {
		return a.fracted();
	}

	template<class T, size_t N>
	[[nodiscard]] _MSTD_HOST_DEVICE _MSTD_CONSTEXPR20 vec<N, T> mod(const vec<N, T>& a, const T& y) noexcept {
		return a.modded(y);
	}

	template<class T, size_t N>
	[[nodiscard]] _MSTD_HOST_DEVICE _MSTD_CONSTEXPR20 vec<N, T> mod(const vec<N, T>& a, const vec<N, T>& b) noexcept {
		return a.modded(b);
	}

	template<class T, size_t N>
	[[nodiscard]] _MSTD_HOST_DEVICE _MSTD_CONSTEXPR20 vec<N, T> pow(const vec<N, T>& a, const T& y) noexcept {
		return a.powed(y);
	}

	template<class T, size_t N>
	[[nodiscard]] _MSTD_HOST_DEVICE _MSTD_CONSTEXPR20 vec<N, T> pow(const vec<N, T>& a, const vec<N, T>& b) noexcept {
		return a.powed(b);
	}

	template<class T, size_t N>
	[[nodiscard]] _MSTD_HOST_DEVICE _MSTD_CONSTEXPR20 vec<N, T> clamp(const vec<N, T>& a, const T& minVal,
	  const T& maxVal) noexcept {
		return a.clamped(minVal, maxVal);
	}

	template<class T, size_t N>
	[[nodiscard]] _MSTD_HOST_DEVICE _MSTD_CONSTEXPR20 vec<N, T> clamp(const vec<N, T>& a, const vec<N, T>& minVal,
	  const vec<N, T>& maxVal) noexcept {
		return a.clamped(minVal, maxVal);
	}

	template<class T, size_t N>
	[[nodiscard]] _MSTD_HOST_DEVICE _MSTD_CONSTEXPR20 vec<N, T> step(const T& edge, const vec<N, T>& a) noexcept {
		return a.stepped(edge);
	}

	template<class T, size_t N>
	[[nodiscard]] _MSTD_HOST_DEVICE _MSTD_CONSTEXPR20 vec<N, T> step(const vec<N, T>& edge, const vec<N, T>& a) noexcept {
		return a.stepped(edge);
	}

	#pragma endregion // EXTRA_OPERATORS
} // namespace mstd

	#include <mstd/quat.hpp>
#endif
