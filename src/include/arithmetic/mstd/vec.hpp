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
#include <mstd/hash.hpp>
#include <mstd/math_functions.hpp>

/**
 * @defgroup mstd_arithmetic_vec vec
 * @ingroup mstd_arithmetic
 * @brief N-dimensional vector (<mstd/vec.hpp>).
 * @{
 */
#pragma region VEC_MACROS
// generates mutable and const accessor of the component with given index (if vector has it)
#define _MSTD_VEC_COMPONENT(name, idx)                                                                                    \
	_MSTD_ENABLE_IF_TEMPLATE(Type = value_type, (N > (idx) && std::is_same_v<Type, value_type>))                          \
	_MSTD_HOST_DEVICE _MSTD_CONSTEXPR20 T& name() noexcept _MSTD_REQUIRES(N > (idx)) { return _values[idx]; }             \
	_MSTD_ENABLE_IF_TEMPLATE(Type = value_type, (N > (idx) && std::is_same_v<Type, value_type>))                          \
	_MSTD_HOST_DEVICE _MSTD_CONSTEXPR20 const T& name() const noexcept _MSTD_REQUIRES(N > (idx)) { return _values[idx]; }

// generates compound (vec @= vec, vec @= scalar) and binary (vec @ vec, vec @ scalar) operators
// scalars are passed by value: in v /= v[0] a reference would change during the operation
#define _MSTD_VEC_OPERATOR(op, compound_op)                                                              \
	_MSTD_HOST_DEVICE _MSTD_CONSTEXPR20 vec& operator compound_op(const vec& other) noexcept {           \
			for (size_t i = 0; i != N; ++i) { _values[i] compound_op other._values[i]; }                 \
		return *this;                                                                                    \
	}                                                                                                    \
	_MSTD_HOST_DEVICE _MSTD_CONSTEXPR20 vec& operator compound_op(const T other) noexcept {              \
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
	namespace utils {
		/**
		 * @brief Alignment of vec<N, T> and quat<T> (N = 4) storage.
		 *
		 * With MSTD_ENABLE_ALIGNED_TYPES types whose size is a multiple of 16 bytes (vec4, dvec2, mat4 columns, fquat, ...)
		 * are aligned to 16 bytes, so they can be loaded with one 128-bit instruction (SIMD, CUDA/HIP). Sizes never change.
		 */
		template<size_t N, class T>
		inline constexpr size_t vec_alignment =
#ifdef MSTD_ENABLE_ALIGNED_TYPES
		  (N * sizeof(T)) % 16 == 0 ? 16 : alignof(T);
#else
		  alignof(T);
#endif

		/// @brief Type used to write values of T (characters are written as numbers).
		template<class T>
		using format_value_t = std::conditional_t<sizeof(T) == 1 && !std::is_same_v<T, bool>, int, T>;
	} // namespace utils

/**
 * @brief N-dimensional vector of arithmetic values, usable in CUDA/HIP device code.
 * @tparam N number of components (> 0)
 * @tparam T type of components
 */
#if _MSTD_HAS_CXX20
	template<size_t N, arithmetic T>
	requires (N > 0)
#else
	template<size_t N, class T, std::enable_if_t<(N > 0 && std::is_arithmetic_v<T>), bool>>
#endif
	class vec {
	public:
		/// @brief Number of components.
		static constexpr size_t size = N;
		/// @brief Type of components.
		using value_type			 = T;

	private:
		/// @brief Components.
		alignas(utils::vec_alignment<N, T>) T _values[N] = {};

		/// @brief Copies the first min(ON, N) values (with conversion to T).
		template<size_t ON, class OT>
		_MSTD_HOST_DEVICE _MSTD_CONSTEXPR20 void _copy_values_from(const OT* values) noexcept {
				for (size_t i = 0; i != (ON < N ? ON : N); ++i) { _values[i] = static_cast<T>(values[i]); }
		}

	public:
#pragma region CONSTRUCTORS
		/// @brief Zero vector.
		constexpr vec() noexcept = default;

		/// @brief Vector with every component equal to value (like in GLSL, same as fill()).
#if _MSTD_HAS_CXX20
		template<arithmetic OT>
#else
		template<class OT, std::enable_if_t<std::is_arithmetic_v<OT>, bool> = true>
#endif
		_MSTD_HOST_DEVICE constexpr explicit vec(const OT& value) noexcept {
				for (size_t i = 0; i != N; ++i) { _values[i] = static_cast<T>(value); }
		}

		/// @brief Vector from two or more components, missing components are zero.
#if _MSTD_HAS_CXX20
		template<arithmetic... Ts>
		requires (sizeof...(Ts) > 1 && sizeof...(Ts) <= N)
#else
		template<class... Ts, std::enable_if_t<(sizeof...(Ts) > 1 && sizeof...(Ts) <= N && are_arithmetic_v<Ts...>), bool> = true>
#endif
		_MSTD_HOST_DEVICE constexpr vec(const Ts&... values) noexcept : _values { static_cast<T>(values)... } {
		}

		/// @brief Vector from a shorter vector and the remaining components.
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

		/// @brief Vector from an array, missing components are zero.
#if _MSTD_HAS_CXX20
		template<size_t TN, arithmetic OT>
#else
		template<size_t TN, class OT, std::enable_if_t<std::is_arithmetic_v<OT>, bool> = true>
#endif
		_MSTD_HOST_DEVICE _MSTD_CONSTEXPR20 vec(const OT (&values)[TN]) noexcept {
			_copy_values_from<TN>(values);
		}

		/// @brief Vector from count values, missing components are zero.
#if _MSTD_HAS_CXX20
		template<arithmetic OT>
#else
		template<class OT, std::enable_if_t<std::is_arithmetic_v<OT>, bool> = true>
#endif
		_MSTD_HOST_DEVICE _MSTD_CONSTEXPR20 vec(const OT* values, const size_t count) noexcept {
				for (size_t i = 0; i != (count < N ? count : N); ++i) { _values[i] = static_cast<T>(values[i]); }
		}

		/// @brief Vector from a vector of the same size and other type.
#if _MSTD_HAS_CXX20
		template<arithmetic OT>
		requires (!std::is_same_v<OT, T>)
#else
		template<class OT, std::enable_if_t<!std::is_same_v<OT, T>, bool> = true>
#endif
		_MSTD_HOST_DEVICE _MSTD_CONSTEXPR20 vec(const vec<N, OT>& other) noexcept {
			_copy_values_from<N>(other.data());
		}

		/// @brief Vector from a vector of other size, missing components are zero (explicit: mat4 * vec3 would skip the
		/// translation).
#if _MSTD_HAS_CXX20
		template<size_t ON, arithmetic OT>
		requires (ON != N)
#else
		template<size_t ON, class OT, std::enable_if_t<ON != N, bool> = true>
#endif
		_MSTD_HOST_DEVICE _MSTD_CONSTEXPR20 explicit vec(const vec<ON, OT>& other) noexcept {
			_copy_values_from<ON>(other.data());
		}

		/// @brief 3D vector as the cross product of two vectors.
#if _MSTD_HAS_CXX20
		template<arithmetic AT, arithmetic BT, size_t ON>
		requires (ON == 3 && N == 3)
#else
		template<class AT, class BT, size_t ON, std::enable_if_t<(ON == 3 && N == 3), bool> = true>
#endif
		_MSTD_HOST_DEVICE _MSTD_CONSTEXPR20 vec(const vec<ON, AT>& other_a, const vec<ON, BT>& other_b) noexcept
			: vec(vec<3, T>(other_a).cross(vec<3, T>(other_b))) {
		}

#pragma endregion // CONSTRUCTORS

#pragma region PREDEFINED

		/// @brief Zero vector.
		[[nodiscard]] _MSTD_HOST_DEVICE static constexpr vec zero() noexcept { return vec(); }

		/// @brief Vector of ones.
		[[nodiscard]] _MSTD_HOST_DEVICE static _MSTD_CONSTEXPR20 vec one() noexcept { return vec(T(1)); }

		/// @brief Vector with every component equal to value.
		[[nodiscard]] _MSTD_HOST_DEVICE static _MSTD_CONSTEXPR20 vec fill(const T& value) noexcept { return vec(value); }

#pragma endregion // PREDEFINED

#pragma region PREDEFINED_CHECKS

		/// @brief Checks if every component is zero.
		[[nodiscard]] _MSTD_HOST_DEVICE _MSTD_CONSTEXPR20 bool is_zero() const noexcept { return is_filled_with(T(0)); }

		/// @brief Checks if every component is one.
		[[nodiscard]] _MSTD_HOST_DEVICE _MSTD_CONSTEXPR20 bool is_one() const noexcept { return is_filled_with(T(1)); }

		/// @brief Checks if every component equals value.
		[[nodiscard]] _MSTD_HOST_DEVICE _MSTD_CONSTEXPR20 bool is_filled_with(const T& value) const noexcept {
				for (size_t i = 0; i != N; ++i) {
						if (_values[i] != value) { return false; }
				}
			return true;
		}

		/// @brief Checks if the length is (approximately) one.
		[[nodiscard]] _MSTD_HOST_DEVICE _MSTD_CONSTEXPR20 bool is_normalized() const noexcept { return is_equal(length(), T(1)); }

#pragma endregion // PREDEFINED_CHECKS

#pragma region VECTOR_GETTERS
		/// @brief Components x, y, z, w (or colors r, g, b, a, texture coordinates s, t, p, q like in GLSL or u, v, or sizes
		/// width, height, depth), available only if the vector is long enough.
		/// @{
		_MSTD_VEC_COMPONENT(x, 0)
		_MSTD_VEC_COMPONENT(r, 0)
		_MSTD_VEC_COMPONENT(s, 0)
		_MSTD_VEC_COMPONENT(u, 0)
		_MSTD_VEC_COMPONENT(width, 0)
		_MSTD_VEC_COMPONENT(y, 1)
		_MSTD_VEC_COMPONENT(g, 1)
		_MSTD_VEC_COMPONENT(t, 1)
		_MSTD_VEC_COMPONENT(v, 1)
		_MSTD_VEC_COMPONENT(height, 1)
		_MSTD_VEC_COMPONENT(z, 2)
		_MSTD_VEC_COMPONENT(b, 2)
		_MSTD_VEC_COMPONENT(p, 2)
		_MSTD_VEC_COMPONENT(depth, 2)
		_MSTD_VEC_COMPONENT(w, 3)
		_MSTD_VEC_COMPONENT(a, 3)
		_MSTD_VEC_COMPONENT(q, 3)
		/// @}

		/// @brief Component I for structured bindings, e.g. auto [x, y, z] = v;
		/// @{
		template<size_t I>
		[[nodiscard]] _MSTD_HOST_DEVICE constexpr T& get() & noexcept {
			static_assert(I < N,
			  _MSTD_STATIC_ASSERT_MESSAGE("component index out of range", utils::static_message("component index ")
																			.append(I)
																			.append(" out of range of a vector of ")
																			.append(N)
																			.append(" components")));
			return _values[I];
		}

		template<size_t I>
		[[nodiscard]] _MSTD_HOST_DEVICE constexpr const T& get() const& noexcept {
			static_assert(I < N,
			  _MSTD_STATIC_ASSERT_MESSAGE("component index out of range", utils::static_message("component index ")
																			.append(I)
																			.append(" out of range of a vector of ")
																			.append(N)
																			.append(" components")));
			return _values[I];
		}

		template<size_t I>
		[[nodiscard]] _MSTD_HOST_DEVICE constexpr T&& get() && noexcept {
			static_assert(I < N,
			  _MSTD_STATIC_ASSERT_MESSAGE("component index out of range", utils::static_message("component index ")
																			.append(I)
																			.append(" out of range of a vector of ")
																			.append(N)
																			.append(" components")));
			return std::move(_values[I]);
		}

		template<size_t I>
		[[nodiscard]] _MSTD_HOST_DEVICE constexpr const T&& get() const&& noexcept {
			static_assert(I < N,
			  _MSTD_STATIC_ASSERT_MESSAGE("component index out of range", utils::static_message("component index ")
																			.append(I)
																			.append(" out of range of a vector of ")
																			.append(N)
																			.append(" components")));
			return std::move(_values[I]);
		}

		/// @}

		/// @brief Pointer to the components.
		[[nodiscard]] _MSTD_HOST_DEVICE constexpr T* data() noexcept { return _values; }

		/// @brief Pointer to the components.
		[[nodiscard]] _MSTD_HOST_DEVICE constexpr const T* data() const noexcept { return _values; }

#pragma endregion // VECTOR_GETTERS

#pragma region SWIZZLE
	private:
		/// @brief Index of a swizzle component: x/r = 0, y/g = 1, z/b = 2, w/a = 3 or the index itself.
		template<auto C>
		[[nodiscard]] _MSTD_HOST_DEVICE static constexpr size_t _swizzle_index() noexcept {
				if constexpr (std::is_same_v<decltype(C), char>) {
					constexpr size_t idx = C == 'x' || C == 'r' || C == 's' || C == 'u' ? 0 :
										   C == 'y' || C == 'g' || C == 't' || C == 'v' ? 1 :
										   C == 'z' || C == 'b' || C == 'p'				? 2 :
										   C == 'w' || C == 'a' || C == 'q'				? 3 :
																						  N;
					static_assert(idx < N,
					  _MSTD_STATIC_ASSERT_MESSAGE(
						"swizzle component has to be one of x, y, z, w, r, g, b, a, s, t, p, q, u, v and exist in the vector",
						utils::static_message("swizzle component '")
						  .append(C)
						  .append("' is not one of x, y, z, w, r, g, b, a, s, t, p, q, u, v or does not exist in a vector of ")
						  .append(N)
						  .append(" components")
					  ));
					return idx;
				}
				else {
					static_assert(std::is_integral_v<decltype(C)> && static_cast<size_t>(C) < N, "swizzle index out of range");
					return static_cast<size_t>(C);
				}
		}

		/// @brief Checks if every swizzle component is different.
		template<auto... Cs>
		[[nodiscard]] _MSTD_HOST_DEVICE static constexpr bool _unique_swizzle() noexcept {
			constexpr size_t indexes[] = { _swizzle_index<Cs>()... };
				for (size_t i = 0; i != sizeof...(Cs); ++i) {
						for (size_t j = i + 1; j != sizeof...(Cs); ++j) {
								if (indexes[i] == indexes[j]) { return false; }
						}
				}
			return true;
		}

	public:
		/**
		 * @brief Vector of the selected components, e.g. swizzle<'z', 'y', 'x'>(), swizzle<'r', 'g'>() or swizzle<2, 0>().
		 * @tparam Cs components: characters x, y, z, w or r, g, b, a or s, t, p, q or u, v, or indexes (can repeat)
		 */
		template<auto... Cs>
		[[nodiscard]] _MSTD_HOST_DEVICE constexpr vec<sizeof...(Cs), T> swizzle() const noexcept {
			static_assert(sizeof...(Cs) > 0, "swizzle needs at least one component");
			return vec<sizeof...(Cs), T>(_values[_swizzle_index<Cs>()]...);
		}

		/**
		 * @brief Sets the selected components, e.g. set_swizzle<'x', 'z'>(vec2(1, 2)) sets x = 1 and z = 2.
		 * @tparam Cs components (see swizzle()), each at most once
		 */
		template<auto... Cs>
		_MSTD_HOST_DEVICE constexpr vec& set_swizzle(const vec<sizeof...(Cs), T> values) noexcept {
			static_assert(sizeof...(Cs) > 0, "swizzle needs at least one component");
			static_assert(_unique_swizzle<Cs...>(), "every swizzle component can be set only once");
			size_t i = 0;
			((_values[_swizzle_index<Cs>()] = values[i++]), ...);
			return *this;
		}

#pragma endregion // SWIZZLE

#pragma region VECTOR_OPERATIONS

		/// @brief Euclidean length.
		[[nodiscard]] _MSTD_HOST_DEVICE _MSTD_CONSTEXPR20 T length() const noexcept {
			return static_cast<T>(std::sqrt(dot(*this)));
		}

		/// @brief Scales the vector to length one (zero vector stays unchanged).
		_MSTD_HOST_DEVICE _MSTD_CONSTEXPR20 vec& normalize() noexcept {
#if _MSTD_DEVICE_CODE
				if constexpr (std::is_floating_point_v<T>) {
					const T sq = dot(*this);
					return sq == T(0) ? *this : (*this *= utils::rsqrt(sq));
				}
#endif
			const T len = length();
			return len == T(0) ? *this : (*this /= len);
		}

		/// @brief Normalized copy (see normalize()).
		[[nodiscard]] _MSTD_HOST_DEVICE _MSTD_CONSTEXPR20 vec normalized() const noexcept { return vec(*this).normalize(); }

		/// @brief Dot product.
		[[nodiscard]] _MSTD_HOST_DEVICE _MSTD_CONSTEXPR20 T dot(const vec& other) const noexcept {
			T res = T(0);
				for (size_t i = 0; i != N; ++i) { res += _values[i] * other._values[i]; }
			return res;
		}

		/// @brief Angle to other vector in radians (0 if any of them is zero).
		[[nodiscard]] _MSTD_HOST_DEVICE _MSTD_CONSTEXPR20 T angle_between(const vec& other) const noexcept {
			using real = utils::angle_t<T>;
			vec<N, real> a(*this), b(other);
			const real a_length = a.length(), b_length = b.length();
				if (a_length == real(0) || b_length == real(0)) { return T(0); }
			a /= a_length;
			b /= b_length;
			// acos of the dot product would lose small angles
			return static_cast<T>(real(2) * std::atan2((a - b).length(), (a + b).length()));
		}

		/// @brief Reflects the direction around the (normalized) normal.
		_MSTD_HOST_DEVICE _MSTD_CONSTEXPR20 vec& reflect(const vec& normal) noexcept {
			return *this -= normal * (T(2) * dot(normal));
		}

		/// @brief Reflected copy (see reflect()).
		[[nodiscard]] _MSTD_HOST_DEVICE _MSTD_CONSTEXPR20 vec reflected(const vec& normal) const noexcept {
			return vec(*this).reflect(normal);
		}

		/**
		 * @brief Refracts the direction through the surface with the normal, zero vector for a total internal reflection
		 * (like in GLSL).
		 * @param normal normalized surface normal
		 * @param eta ratio of refraction indices
		 */
		_MSTD_HOST_DEVICE _MSTD_CONSTEXPR20 vec& refract(const vec& normal, const T& eta) noexcept {
			return *this = refracted(normal, eta);
		}

		/// @brief Refracted copy (see refract()).
		[[nodiscard]] _MSTD_HOST_DEVICE _MSTD_CONSTEXPR20 vec refracted(const vec& normal, const T& eta) const noexcept {
			const T cos_theta = utils::min((-*this).dot(normal), T(1));
			const T parallel  = T(1) - (eta * eta * (T(1) - (cos_theta * cos_theta))); // squared length of the parallel part
				if (parallel < T(0)) { return vec(); }
			return ((*this + (normal * cos_theta)) * eta) - (normal * static_cast<T>(std::sqrt(parallel)));
		}

		// clang-format off
		/// @brief Clamps components to [0, 1] (in place / copy).
		/// @{
		_MSTD_VEC_ELEMENT_WISE(saturate, saturated, (), (), ::mstd::saturate(_values[i]))
		/// @}
		/// @brief Fractional part of components (in place / copy).
		/// @{
		_MSTD_VEC_ELEMENT_WISE(fract, fracted, (), (), ::mstd::fract(_values[i]))
		/// @}
		/// @brief Modulo of components by divisor, floored for floats, integers modulo 0 are unchanged (in place / copy).
		/// @{
		_MSTD_VEC_ELEMENT_WISE(mod, modded, (const T divisor), (divisor), _mod(_values[i], divisor))
		/// @}
		/// @brief Component-wise modulo, floored for floats, integers modulo 0 are unchanged (in place / copy).
		/// @{
		_MSTD_VEC_ELEMENT_WISE(mod, modded, (const vec& other), (other), _mod(_values[i], other._values[i]))
		/// @}
		/// @brief Raises components to exponent (in place / copy).
		/// @{
		_MSTD_VEC_ELEMENT_WISE(pow, powed, (const T exponent), (exponent), std::pow(_values[i], exponent))
		/// @}
		/// @brief Component-wise power (in place / copy).
		/// @{
		_MSTD_VEC_ELEMENT_WISE(pow, powed, (const vec& other), (other), std::pow(_values[i], other._values[i]))
		/// @}
		/// @brief Clamps components to [min_val, max_val] (in place / copy).
		/// @{
		_MSTD_VEC_ELEMENT_WISE(clamp, clamped, (const T min_val, const T max_val), (min_val, max_val),
			utils::clamp(_values[i], min_val, max_val))
		/// @}
		/// @brief Component-wise clamp (in place / copy).
		/// @{
		_MSTD_VEC_ELEMENT_WISE(clamp, clamped, (const vec& min_val, const vec& max_val), (min_val, max_val),
			utils::clamp(_values[i], min_val._values[i], max_val._values[i]))
		/// @}
		/// @brief 0 for components below edge, 1 otherwise (in place / copy).
		/// @{
		_MSTD_VEC_ELEMENT_WISE(step, stepped, (const T edge), (edge), ::mstd::step(edge, _values[i]))
		/// @}
		/// @brief Component-wise step (in place / copy).
		/// @{
		_MSTD_VEC_ELEMENT_WISE(step, stepped, (const vec& edge), (edge), ::mstd::step(edge._values[i], _values[i]))
		/// @}
		// clang-format on

#pragma region VECTOR_3_OPERATIONS
		/// @brief Cross product (3D only).
		_MSTD_ENABLE_IF_TEMPLATE(Type = value_type, (N == 3 && std::is_same_v<Type, value_type>))

		[[nodiscard]] _MSTD_HOST_DEVICE _MSTD_CONSTEXPR20 vec cross(const vec& other) const noexcept _MSTD_REQUIRES(N == 3) {
			return vec((_values[1] * other._values[2]) - (_values[2] * other._values[1]),
			  (_values[2] * other._values[0]) - (_values[0] * other._values[2]),
			  (_values[0] * other._values[1]) - (_values[1] * other._values[0]));
		}

		/// @brief Rotates around the axis by radians (3D only).
		_MSTD_ENABLE_IF_TEMPLATE(Type = value_type, (N == 3 && std::is_same_v<Type, value_type>))

		_MSTD_HOST_DEVICE _MSTD_CONSTEXPR20 vec& rotate(const vec& axis, const T& radians) noexcept _MSTD_REQUIRES(N == 3) {
			const quat<T> q = quat<T>::rotation(axis, radians);
			return *this	= (q * quat<T>(T(0), *this) * q.inverted()).v;
		}

		/// @brief Rotated copy (see rotate()).
		_MSTD_ENABLE_IF_TEMPLATE(Type = value_type, (N == 3 && std::is_same_v<Type, value_type>))

		[[nodiscard]] _MSTD_HOST_DEVICE _MSTD_CONSTEXPR20 vec rotated(const vec& axis,
		  const T& radians) const noexcept _MSTD_REQUIRES(N == 3) {
			return vec(*this).rotate(axis, radians);
		}

#pragma endregion // VECTOR_3_OPERATIONS
#pragma endregion // VECTOR_OPERATIONS

#pragma region OPERATORS
		/// @brief Component-wise addition of a vector or scalar.
		/// @{
		_MSTD_VEC_OPERATOR(+, +=)
		/// @}
		/// @brief Component-wise subtraction of a vector or scalar.
		/// @{
		_MSTD_VEC_OPERATOR(-, -=)
		/// @}
		/// @brief Component-wise multiplication by a vector or scalar.
		/// @{
		_MSTD_VEC_OPERATOR(*, *=)
		/// @}

		/// @brief Component-wise division, division by zero vector leaves the vector unchanged. For integers also a component
		/// divided by zero is unchanged.
		_MSTD_HOST_DEVICE _MSTD_CONSTEXPR20 vec& operator/=(const vec& other) noexcept {
				if (other.is_zero()) { return *this; }
				for (size_t i = 0; i != N; ++i) {
						if constexpr (std::is_integral_v<T>) {
								if (other._values[i] == T(0)) { continue; }
						}
					_values[i] /= other._values[i];
				}
			return *this;
		}

		/// @brief Division by scalar, division by zero leaves the vector unchanged.
		_MSTD_HOST_DEVICE _MSTD_CONSTEXPR20 vec& operator/=(const T other) noexcept {
				if (other == T(0)) { return *this; }
				for (size_t i = 0; i != N; ++i) { _values[i] /= other; }
			return *this;
		}

		/// @brief Component-wise division (see operator/=).
		[[nodiscard]] _MSTD_HOST_DEVICE _MSTD_CONSTEXPR20 vec operator/(const vec& other) const noexcept {
			return vec(*this) /= other;
		}

		/// @brief Division by scalar (see operator/=).
		[[nodiscard]] _MSTD_HOST_DEVICE _MSTD_CONSTEXPR20 vec operator/(const T& other) const noexcept {
			return vec(*this) /= other;
		}

		/// @brief Scalar times vector.
		[[nodiscard]] friend _MSTD_HOST_DEVICE _MSTD_CONSTEXPR20 vec operator*(const T& other, const vec& vector) noexcept {
			return vector * other;
		}

		/// @brief Copy of the vector.
		[[nodiscard]] _MSTD_HOST_DEVICE _MSTD_CONSTEXPR20 vec operator+() const noexcept { return *this; }

		/// @brief Negated vector.
		[[nodiscard]] _MSTD_HOST_DEVICE _MSTD_CONSTEXPR20 vec operator-() const noexcept { return *this * T(-1); }

		/// @brief Adds one to every component.
		_MSTD_HOST_DEVICE _MSTD_CONSTEXPR20 vec& operator++() noexcept { return *this += T(1); }

		/// @brief Adds one to every component, returns the previous value.
		_MSTD_HOST_DEVICE _MSTD_CONSTEXPR20 vec operator++(int) noexcept {
			const vec old = *this;
			*this += T(1);
			return old;
		}

		/// @brief Subtracts one from every component.
		_MSTD_HOST_DEVICE _MSTD_CONSTEXPR20 vec& operator--() noexcept { return *this -= T(1); }

		/// @brief Subtracts one from every component, returns the previous value.
		_MSTD_HOST_DEVICE _MSTD_CONSTEXPR20 vec operator--(int) noexcept {
			const vec old = *this;
			*this -= T(1);
			return old;
		}

		/// @brief Exact comparison, vectors of different sizes are never equal.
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

		/// @brief Negation of operator==.
		template<size_t ON>
		[[nodiscard]] _MSTD_HOST_DEVICE _MSTD_CONSTEXPR20 bool operator!=(const vec<ON, T>& other) const noexcept {
			return !(*this == other);
		}

		/// @brief Pointer to the components (explicit: an implicit one would compare addresses in a < b).
		[[nodiscard]] _MSTD_HOST_DEVICE constexpr explicit operator const T*() const noexcept { return _values; }

		/// @brief Component at idx (unchecked).
		[[nodiscard]] _MSTD_HOST_DEVICE constexpr T& operator[](const size_t idx) noexcept { return _values[idx]; }

		/// @brief Component at idx (unchecked).
		[[nodiscard]] _MSTD_HOST_DEVICE constexpr const T& operator[](const size_t idx) const noexcept { return _values[idx]; }

		/// @brief Writes the vector as [x, y, ...], numbers have the format of the stream (std::setprecision, std::fixed, ...).
		friend std::ostream& operator<<(std::ostream& str, const vec& vector) {
			str << "[";
				for (size_t i = 0; i != N; ++i) {
					str << (i == 0 ? "" : ", ") << static_cast<utils::format_value_t<T>>(vector[i]);
				}
			return str << "]";
		}

#pragma endregion // OPERATORS

	private:
		/// @brief Floored modulo for floats, % for integers (value for divisor 0).
		[[nodiscard]] _MSTD_HOST_DEVICE static _MSTD_CONSTEXPR23 T _mod(const T& value, const T& divisor) noexcept {
				if constexpr (std::is_floating_point_v<T>) { return value - (divisor * std::floor(value / divisor)); }
				else { return divisor == T(0) ? value : static_cast<T>(value % divisor); }
		}
	};

#undef _MSTD_VEC_COMPONENT
#undef _MSTD_VEC_OPERATOR
#undef _MSTD_VEC_ELEMENT_WISE

#pragma region EXTRA_OPERATORS

	/// @brief Length of a vector.
	template<class T, size_t N>
	[[nodiscard]] _MSTD_HOST_DEVICE _MSTD_CONSTEXPR20 T length(const vec<N, T>& a) noexcept {
		return a.length();
	}

	/// @brief Normalized copy of a vector.
	template<class T, size_t N>
	[[nodiscard]] _MSTD_HOST_DEVICE _MSTD_CONSTEXPR20 vec<N, T> normalize(const vec<N, T>& a) noexcept {
		return a.normalized();
	}

	/// @brief Component-wise maximum.
	template<class T, size_t N>
	[[nodiscard]] _MSTD_HOST_DEVICE _MSTD_CONSTEXPR20 vec<N, T> max(const vec<N, T>& a, const vec<N, T>& b) noexcept {
		vec<N, T> res;
			for (size_t i = 0; i != N; ++i) { res[i] = utils::max(a[i], b[i]); }
		return res;
	}

	/// @brief Component-wise minimum.
	template<class T, size_t N>
	[[nodiscard]] _MSTD_HOST_DEVICE _MSTD_CONSTEXPR20 vec<N, T> min(const vec<N, T>& a, const vec<N, T>& b) noexcept {
		vec<N, T> res;
			for (size_t i = 0; i != N; ++i) { res[i] = utils::min(a[i], b[i]); }
		return res;
	}

	/// @brief Dot product.
	template<class T, size_t N>
	[[nodiscard]] _MSTD_HOST_DEVICE _MSTD_CONSTEXPR20 T dot(const vec<N, T>& a, const vec<N, T>& b) noexcept {
		return a.dot(b);
	}

/// @brief Cross product of 3D vectors.
#if _MSTD_HAS_CXX20
	template<class T, size_t N>
	requires (N == 3)
#else
	template<class T, size_t N, std::enable_if_t<(N == 3), bool> = true>
#endif
	[[nodiscard]] _MSTD_HOST_DEVICE _MSTD_CONSTEXPR20 vec<N, T> cross(const vec<N, T>& a, const vec<N, T>& b) noexcept {
		return a.cross(b);
	}

	/// @brief Angle between vectors in radians.
	template<class T, size_t N>
	[[nodiscard]] _MSTD_HOST_DEVICE _MSTD_CONSTEXPR20 T angle_between(const vec<N, T>& a, const vec<N, T>& b) noexcept {
		return a.angle_between(b);
	}

	/// @brief Direction reflected around the normal.
	template<class T, size_t N>
	[[nodiscard]] _MSTD_HOST_DEVICE _MSTD_CONSTEXPR20 vec<N, T> reflect(const vec<N, T>& dir, const vec<N, T>& normal) noexcept {
		return dir.reflected(normal);
	}

	/// @brief Direction refracted through the surface (see vec::refract()).
	template<class T, size_t N>
	[[nodiscard]] _MSTD_HOST_DEVICE _MSTD_CONSTEXPR20 vec<N, T> refract(const vec<N, T>& dir, const vec<N, T>& normal,
	  const T& eta) noexcept {
		return dir.refracted(normal, eta);
	}

	/// @brief Components clamped to [0, 1].
	template<class T, size_t N>
	[[nodiscard]] _MSTD_HOST_DEVICE _MSTD_CONSTEXPR20 vec<N, T> saturate(const vec<N, T>& a) noexcept {
		return a.saturated();
	}

	/// @brief Fractional parts of components.
	template<class T, size_t N>
	[[nodiscard]] _MSTD_HOST_DEVICE _MSTD_CONSTEXPR20 vec<N, T> fract(const vec<N, T>& a) noexcept {
		return a.fracted();
	}

	/// @brief Components modulo y.
	template<class T, size_t N>
	[[nodiscard]] _MSTD_HOST_DEVICE _MSTD_CONSTEXPR20 vec<N, T> mod(const vec<N, T>& a, const T& y) noexcept {
		return a.modded(y);
	}

	/// @brief Component-wise modulo.
	template<class T, size_t N>
	[[nodiscard]] _MSTD_HOST_DEVICE _MSTD_CONSTEXPR20 vec<N, T> mod(const vec<N, T>& a, const vec<N, T>& b) noexcept {
		return a.modded(b);
	}

	/// @brief Components raised to y.
	template<class T, size_t N>
	[[nodiscard]] _MSTD_HOST_DEVICE _MSTD_CONSTEXPR20 vec<N, T> pow(const vec<N, T>& a, const T& y) noexcept {
		return a.powed(y);
	}

	/// @brief Component-wise power.
	template<class T, size_t N>
	[[nodiscard]] _MSTD_HOST_DEVICE _MSTD_CONSTEXPR20 vec<N, T> pow(const vec<N, T>& a, const vec<N, T>& b) noexcept {
		return a.powed(b);
	}

	/// @brief Components clamped to [min_val, max_val].
	template<class T, size_t N>
	[[nodiscard]] _MSTD_HOST_DEVICE _MSTD_CONSTEXPR20 vec<N, T> clamp(const vec<N, T>& a, const T& min_val,
	  const T& max_val) noexcept {
		return a.clamped(min_val, max_val);
	}

	/// @brief Component-wise clamp.
	template<class T, size_t N>
	[[nodiscard]] _MSTD_HOST_DEVICE _MSTD_CONSTEXPR20 vec<N, T> clamp(const vec<N, T>& a, const vec<N, T>& min_val,
	  const vec<N, T>& max_val) noexcept {
		return a.clamped(min_val, max_val);
	}

	/// @brief 0 for components below edge, 1 otherwise.
	template<class T, size_t N>
	[[nodiscard]] _MSTD_HOST_DEVICE _MSTD_CONSTEXPR20 vec<N, T> step(const T& edge, const vec<N, T>& a) noexcept {
		return a.stepped(edge);
	}

	/// @brief Component-wise step.
	template<class T, size_t N>
	[[nodiscard]] _MSTD_HOST_DEVICE _MSTD_CONSTEXPR20 vec<N, T> step(const vec<N, T>& edge, const vec<N, T>& a) noexcept {
		return a.stepped(edge);
	}

	/// @brief Loads a vector through the read-only data cache in device code (see mstd::ldg).
	template<class T, size_t N>
	[[nodiscard]] _MSTD_HOST_DEVICE vec<N, T> ldg(const vec<N, T>* ptr) noexcept {
		vec<N, T> res;
#if _MSTD_DEVICE_CODE
			if constexpr (alignof(vec<N, T>) == 16) { // 128-bit loads (MSTD_ENABLE_ALIGNED_TYPES)
					for (size_t i = 0; i != sizeof(res) / 16; ++i) {
						const uint4 chunk = __ldg(reinterpret_cast<const uint4*>(ptr) + i);
						memcpy(reinterpret_cast<char*>(res.data()) + (i * 16), &chunk, 16);
					}
				return res;
			}
#endif
			for (size_t i = 0; i != N; ++i) { res[i] = ldg(ptr->data() + i); }
		return res;
	}

#pragma endregion // EXTRA_OPERATORS

} // namespace mstd

/// @}

// in a module purview (see the .mpp files) they are defined by the module unit
#ifndef _MSTD_SPECIALIZATIONS_IN_MODULE_PURVIEW
#include <mstd/vec_specializations.hpp>
#endif
#include <mstd/quat.hpp>
#endif
