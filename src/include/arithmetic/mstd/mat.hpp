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
#ifndef _MSTD_MAT_HPP_
#define _MSTD_MAT_HPP_

#include <mstd/config.hpp>

#include <mstd/vec.hpp>

#pragma push_macro("near")
#pragma push_macro("far")
#undef near
#undef far

/**
 * @defgroup mstd_arithmetic_mat mat
 * @ingroup mstd_arithmetic
 * @brief Column-major matrix (<mstd/mat.hpp>).
 * @{
 */
#pragma region MAT_MACROS
#define _MSTD_MAT_FOR_EACH(expr)                          \
		for (size_t x = 0; x != C; ++x) {                 \
				for (size_t y = 0; y != R; ++y) { expr; } \
		}

// generates compound (mat @= scalar) and binary (mat @ scalar) operators
// (the scalar by value: in m /= m[0][0] a reference would change during the operation)
#define _MSTD_MAT_SCALAR_OPERATOR(op, compound_op)                                                     \
	_MSTD_HOST_DEVICE _MSTD_CONSTEXPR20 mat& operator compound_op(const T other) noexcept {            \
			for (size_t x = 0; x != C; ++x) { _values[x] compound_op other; }                          \
		return *this;                                                                                  \
	}                                                                                                  \
	[[nodiscard]] _MSTD_HOST_DEVICE _MSTD_CONSTEXPR20 mat operator op(const T& other) const noexcept { \
		return mat(*this) compound_op other;                                                           \
	}

#define _MSTD_SQUARE_MAT _MSTD_ENABLE_IF_TEMPLATE(Type = value_type, (C == R && std::is_same_v<Type, value_type>))
#define _MSTD_MAT3		 _MSTD_ENABLE_IF_TEMPLATE(Type = value_type, (C == R && C == 3 && std::is_same_v<Type, value_type>))
#define _MSTD_MAT4		 _MSTD_ENABLE_IF_TEMPLATE(Type = value_type, (C == R && C == 4 && std::is_same_v<Type, value_type>))
#pragma endregion

namespace mstd {
/**
 * @brief Column-major matrix of arithmetic values, usable in CUDA/HIP device code.
 * @tparam C number of columns (> 0)
 * @tparam R number of rows (> 0)
 * @tparam T type of values
 */
#if _MSTD_HAS_CXX20
	template<size_t C, size_t R, arithmetic T>
	requires (C > 0 && R > 0)
#else
	template<size_t C, size_t R, class T, std::enable_if_t<(C > 0 && R > 0 && std::is_arithmetic_v<T>), bool>>
#endif
	class mat {
	public:
		/// @brief Number of columns.
		static constexpr size_t columns = C;
		/// @brief Number of rows.
		static constexpr size_t rows	= R;
		/// @brief Number of values.
		static constexpr size_t size	= R * C;
		/// @brief Type of column.
		using column_type				= vec<R, T>;
		/// @brief Type of row.
		using row_type					= vec<C, T>;
		/// @brief Type of values.
		using value_type				= T;

	private:
		/// @brief Columns.
		column_type _values[C] = {};

		/// @brief Determinant of the values of the rows y0 and y1 in the columns x and x + 1.
		[[nodiscard]] _MSTD_HOST_DEVICE _MSTD_CONSTEXPR20 T _sub_determinant(const size_t x, const size_t y0,
		  const size_t y1) const noexcept {
			return static_cast<T>((_values[x][y0] * _values[x + 1][y1]) - (_values[x + 1][y0] * _values[x][y1]));
		}

		/// @brief Cofactor of a 4x4 matrix: 3x3 determinant expanded along a column (a, b, c) with 2x2 determinants.
		[[nodiscard]] _MSTD_HOST_DEVICE static _MSTD_CONSTEXPR20 T _cofactor(const T& a, const T& sub_a, const T& b,
		  const T& sub_b, const T& c, const T& sub_c) noexcept {
			return static_cast<T>((a * sub_a) - (b * sub_b) + (c * sub_c));
		}

		/// @brief Copies values column by column from a table with rows_num values in a column.
		template<class OT>
		_MSTD_HOST_DEVICE _MSTD_CONSTEXPR20 void _copy_values_from(const OT* values, const size_t columns_num,
		  const size_t rows_num) noexcept {
				for (size_t x = 0; x != (columns_num < C ? columns_num : C); ++x) {
					_values[x] = column_type(values + (x * rows_num), rows_num);
				}
		}

	public:
#pragma region CONSTRUCTORS
		/// @brief Zero matrix.
		constexpr mat() noexcept = default;

		/// @brief Matrix from count values in column-major order, missing values are zero.
#if _MSTD_HAS_CXX20
		template<arithmetic OT>
#else
		template<class OT, std::enable_if_t<std::is_arithmetic_v<OT>, bool> = true>
#endif
		_MSTD_HOST_DEVICE _MSTD_CONSTEXPR20 mat(const OT* values, const size_t count) noexcept {
				for (size_t x = 0; x != C && x * R < count; ++x) {
					_values[x] = column_type(values + (x * R), utils::min(count - (x * R), R));
				}
		}

		/// @brief Matrix from a table of columns_num columns with rows_num values each.
#if _MSTD_HAS_CXX20
		template<arithmetic OT>
#else
		template<class OT, std::enable_if_t<std::is_arithmetic_v<OT>, bool> = true>
#endif
		_MSTD_HOST_DEVICE _MSTD_CONSTEXPR20 mat(const OT* values, const size_t columns_num, const size_t rows_num) noexcept {
			_copy_values_from(values, columns_num, rows_num);
		}

		/// @brief Matrix from an array in column-major order.
#if _MSTD_HAS_CXX20
		template<size_t ON, arithmetic OT>
#else
		template<size_t ON, class OT, std::enable_if_t<std::is_arithmetic_v<OT>, bool> = true>
#endif
		_MSTD_HOST_DEVICE _MSTD_CONSTEXPR20 mat(const OT (&values)[ON]) noexcept : mat(&values[0], ON) {
		}

		/// @brief Matrix from an array of columns.
#if _MSTD_HAS_CXX20
		template<size_t OC, size_t OR, arithmetic OT>
#else
		template<size_t OC, size_t OR, class OT, std::enable_if_t<std::is_arithmetic_v<OT>, bool> = true>
#endif
		_MSTD_HOST_DEVICE _MSTD_CONSTEXPR20 mat(const OT (&values)[OC][OR]) noexcept : mat(&values[0][0], OC, OR) {
		}

		/// @brief Matrix with value on the diagonal and zeros elsewhere (like in GLSL), mat4(1.f) is identity.
#if _MSTD_HAS_CXX20
		template<arithmetic OT>
#else
		template<class OT, std::enable_if_t<std::is_arithmetic_v<OT>, bool> = true>
#endif
		_MSTD_HOST_DEVICE _MSTD_CONSTEXPR20 explicit mat(const OT& value) noexcept {
				for (size_t i = 0; i != (C < R ? C : R); ++i) { _values[i][i] = static_cast<T>(value); }
		}

		/// @brief Matrix from two or more values in column-major order, missing values are zero.
#if _MSTD_HAS_CXX20
		template<arithmetic... Ts>
		requires (sizeof...(Ts) > 1 && sizeof...(Ts) <= C * R)
#else
		template<class... Ts,
		  std::enable_if_t<(sizeof...(Ts) > 1 && sizeof...(Ts) <= C * R && are_arithmetic_v<Ts...>), bool> = true>
#endif
		_MSTD_HOST_DEVICE _MSTD_CONSTEXPR20 mat(const Ts&... values) noexcept {
			size_t i = 0;
			((_values[i / R][i % R] = static_cast<T>(values), ++i), ...);
		}

		/// @brief Matrix from count column vectors.
#if _MSTD_HAS_CXX20
		template<size_t VN, arithmetic OT>
#else
		template<size_t VN, class OT, std::enable_if_t<std::is_arithmetic_v<OT>, bool> = true>
#endif
		_MSTD_HOST_DEVICE _MSTD_CONSTEXPR20 mat(const vec<VN, OT>* columns_values, const size_t count) noexcept {
				for (size_t x = 0; x != (count < C ? count : C); ++x) { _values[x] = column_type(columns_values[x]); }
		}

		/// @brief Matrix from an array of column vectors.
#if _MSTD_HAS_CXX20
		template<size_t N, size_t VN, arithmetic OT>
#else
		template<size_t N, size_t VN, class OT, std::enable_if_t<std::is_arithmetic_v<OT>, bool> = true>
#endif
		_MSTD_HOST_DEVICE _MSTD_CONSTEXPR20 mat(const vec<VN, OT> (&columns_values)[N]) noexcept : mat(&columns_values[0], N) {
		}

		/// @brief Matrix from the first column, missing columns are zero.
#if _MSTD_HAS_CXX20
		template<size_t VN, arithmetic OT>
#else
		template<size_t VN, class OT, std::enable_if_t<std::is_arithmetic_v<OT>, bool> = true>
#endif
		_MSTD_HOST_DEVICE _MSTD_CONSTEXPR20 explicit mat(const vec<VN, OT>& column) noexcept : _values { column_type(column) } {
		}

		/// @brief Matrix from two or more column vectors, missing columns are zero.
#if _MSTD_HAS_CXX20
		template<size_t VN, arithmetic... Ts>
		requires (sizeof...(Ts) > 1 && sizeof...(Ts) <= C)
#else
		template<size_t VN, class... Ts,
		  std::enable_if_t<(sizeof...(Ts) > 1 && sizeof...(Ts) <= C && are_arithmetic_v<Ts...>), bool> = true>
#endif
		_MSTD_HOST_DEVICE _MSTD_CONSTEXPR20 mat(const vec<VN, Ts>&... columns_values) noexcept
			: _values { column_type(columns_values)... } {
		}

		/// @brief Matrix from a matrix of the same size and other type.
#if _MSTD_HAS_CXX20
		template<arithmetic OT>
		requires (!std::is_same_v<OT, T>)
#else
		template<class OT, std::enable_if_t<!std::is_same_v<OT, T> && std::is_arithmetic_v<OT>, bool> = true>
#endif
		_MSTD_HOST_DEVICE _MSTD_CONSTEXPR20 mat(const mat<C, R, OT>& other) noexcept {
				for (size_t x = 0; x != C; ++x) { _values[x] = column_type(other[x]); }
		}

		/// @brief Matrix from a matrix of other size, missing values are the ones of the identity matrix (like in GLSL).
#if _MSTD_HAS_CXX20
		template<size_t OC, size_t OR, arithmetic OT>
		requires (OC != C || OR != R)
#else
		template<size_t OC, size_t OR, class OT, std::enable_if_t<(OC != C || OR != R) && std::is_arithmetic_v<OT>, bool> = true>
#endif
		_MSTD_HOST_DEVICE _MSTD_CONSTEXPR20 explicit mat(const mat<OC, OR, OT>& other) noexcept : mat(T(1)) {
				for (size_t x = 0; x != (OC < C ? OC : C); ++x) {
						for (size_t y = 0; y != (OR < R ? OR : R); ++y) { _values[x][y] = static_cast<T>(other[x][y]); }
				}
		}

#pragma endregion // CONSTRUCTORS

#pragma region PREDEFINED

		/// @brief Zero matrix.
		[[nodiscard]] _MSTD_HOST_DEVICE static constexpr mat zero() noexcept { return mat(); }

		/// @brief Matrix of ones.
		[[nodiscard]] _MSTD_HOST_DEVICE static _MSTD_CONSTEXPR20 mat one() noexcept { return fill(T(1)); }

		/// @brief Matrix with every value equal to value.
		[[nodiscard]] _MSTD_HOST_DEVICE static _MSTD_CONSTEXPR20 mat fill(const T& value) noexcept {
			mat res;
				for (size_t x = 0; x != C; ++x) { res._values[x] = column_type::fill(value); }
			return res;
		}

#pragma region PREDEFINED_SQUARE_MATRIX

		/// @brief Identity matrix.
		_MSTD_SQUARE_MAT
		[[nodiscard]] _MSTD_HOST_DEVICE static _MSTD_CONSTEXPR20 mat identity() noexcept _MSTD_REQUIRES(C == R) {
			return fill_identity(T(1));
		}

		/// @brief Diagonal matrix with value on the diagonal, same as mat(value).
		_MSTD_SQUARE_MAT
		[[nodiscard]] _MSTD_HOST_DEVICE static _MSTD_CONSTEXPR20 mat fill_identity(const T& value) noexcept _MSTD_REQUIRES(C ==
																														   R) {
			return mat(value);
		}

		/// @brief Translation matrix.
		_MSTD_ENABLE_IF_TEMPLATE(Type = value_type, (C == R && R > 1 && std::is_same_v<Type, value_type>))

		[[nodiscard]] _MSTD_HOST_DEVICE static _MSTD_CONSTEXPR20 mat translation(
		  const vec<R - 1, Type>& trans_vec
		) noexcept _MSTD_REQUIRES(C == R && R > 1) {
			mat res			   = identity();
			res._values[C - 1] = column_type(trans_vec, T(1));
			return res;
		}

		/// @brief Scale matrix with factors on the diagonal.
		_MSTD_ENABLE_IF_TEMPLATE(Type = value_type, (C == R && R > 1 && std::is_same_v<Type, value_type>))

		[[nodiscard]] _MSTD_HOST_DEVICE static _MSTD_CONSTEXPR20 mat scale(
		  const vec<R - 1, Type>& scale_vec
		) noexcept _MSTD_REQUIRES(C == R && R > 1) {
			mat res = fill_identity(T(1));
				for (size_t i = 0; i != R - 1; ++i) { res._values[i][i] = scale_vec[i]; }
			return res;
		}

		/// @brief Uniform scale matrix, same as scale(vec(scale_factor)): the last value on the diagonal is 1.
		_MSTD_ENABLE_IF_TEMPLATE(Type = value_type, (C == R && R > 1 && std::is_same_v<Type, value_type>))

		[[nodiscard]] _MSTD_HOST_DEVICE static _MSTD_CONSTEXPR20 mat scale(const T& scale_factor) noexcept _MSTD_REQUIRES(
		  C == R && R > 1
		) {
			return scale(vec<R - 1, T>(scale_factor));
		}

#pragma region PREDEFINED_MATRIX_3x3

		/// @brief Maps the rectangle [left, right] x [top, bottom] to [0, width] x [0, height] (3x3).
		_MSTD_MAT3
		[[nodiscard]] _MSTD_HOST_DEVICE static _MSTD_CONSTEXPR20 mat screen(const T& left, const T& right, const T& bottom,
		  const T& top, const T& width, const T& height) noexcept _MSTD_REQUIRES(C == R && C == 3) {
			const T inv_bt = T(1) / (bottom - top);
			const T inv_rl = T(1) / (right - left);

			mat res;
			res._values[0][0] = width * inv_rl;
			res._values[2][0] = -width * left * inv_rl;
			res._values[1][1] = height * inv_bt;
			res._values[2][1] = -height * top * inv_bt;
			return res;
		}

		/// @brief screen() for a rectangle centered at zero.
		_MSTD_MAT3
		[[nodiscard]] _MSTD_HOST_DEVICE static _MSTD_CONSTEXPR20 mat symmetric_screen(const T& right, const T& top,
		  const T& width, const T& height) noexcept _MSTD_REQUIRES(C == R && C == 3) {
			return screen(-right, right, -top, top, width, height);
		}

#pragma endregion // PREDEFINED_MATRIX_3x3

#pragma region PREDEFINED_MATRIX_4x4

		/// @brief Rotation around the X axis.
		_MSTD_MAT4
		[[nodiscard]] _MSTD_HOST_DEVICE static _MSTD_CONSTEXPR20 mat rot_x(const T& radians) noexcept _MSTD_REQUIRES(C == R &&
																													 C == 4) {
			const auto [sin_a, cos_a] = utils::sin_cos(radians);
			return mat(column_type(T(1), T(0), T(0), T(0)), column_type(T(0), cos_a, sin_a, T(0)),
			  column_type(T(0), -sin_a, cos_a, T(0)), column_type(T(0), T(0), T(0), T(1)));
		}

		/// @brief Rotation around the Y axis.
		_MSTD_MAT4
		[[nodiscard]] _MSTD_HOST_DEVICE static _MSTD_CONSTEXPR20 mat rot_y(const T& radians) noexcept _MSTD_REQUIRES(C == R &&
																													 C == 4) {
			const auto [sin_a, cos_a] = utils::sin_cos(radians);
			return mat(column_type(cos_a, T(0), -sin_a, T(0)), column_type(T(0), T(1), T(0), T(0)),
			  column_type(sin_a, T(0), cos_a, T(0)), column_type(T(0), T(0), T(0), T(1)));
		}

		/// @brief Rotation around the Z axis.
		_MSTD_MAT4
		[[nodiscard]] _MSTD_HOST_DEVICE static _MSTD_CONSTEXPR20 mat rot_z(const T& radians) noexcept _MSTD_REQUIRES(C == R &&
																													 C == 4) {
			const auto [sin_a, cos_a] = utils::sin_cos(radians);
			return mat(column_type(cos_a, sin_a, T(0), T(0)), column_type(-sin_a, cos_a, T(0), T(0)),
			  column_type(T(0), T(0), T(1), T(0)), column_type(T(0), T(0), T(0), T(1)));
		}

		/// @brief Rotation around the axis, same as rot(quat::rotation(axis, radians)): identity for a zero axis.
		_MSTD_MAT4
		[[nodiscard]] _MSTD_HOST_DEVICE static _MSTD_CONSTEXPR20 mat rot(const vec<R - 1, Type>& axis,
		  const T& radians) noexcept _MSTD_REQUIRES(C == R && C == 4) {
			const auto [sin_a, cos_a] = utils::sin_cos(radians);
			const T t				  = T(1) - cos_a;
			const vec<R - 1, T> n	  = axis.normalized();
				if (n.is_zero()) { return identity(); }
			const T x = n[0], y = n[1], z = n[2];
			return mat(column_type(cos_a + (x * x * t), (x * y * t) + (z * sin_a), (x * z * t) - (y * sin_a), T(0)),
			  column_type((x * y * t) - (z * sin_a), cos_a + (y * y * t), (y * z * t) + (x * sin_a), T(0)),
			  column_type((x * z * t) + (y * sin_a), (y * z * t) - (x * sin_a), cos_a + (z * z * t), T(0)),
			  column_type(T(0), T(0), T(0), T(1)));
		}

		/// @brief Rotation matrix of the (normalized) quaternion.
		_MSTD_MAT4
		[[nodiscard]] _MSTD_HOST_DEVICE static _MSTD_CONSTEXPR20 mat rot(const quat<T>& quaternion) noexcept _MSTD_REQUIRES(
		  C == R && C == 4
		) {
			const T x = quaternion.v[0], y = quaternion.v[1], z = quaternion.v[2], s = quaternion.s;
			return mat(column_type(T(1) - (T(2) * ((y * y) + (z * z))), T(2) * ((x * y) + (s * z)), T(2) * ((x * z) - (s * y)),
						 T(0)),
			  column_type(T(2) * ((x * y) - (s * z)), T(1) - (T(2) * ((x * x) + (z * z))), T(2) * ((y * z) + (s * x)), T(0)),
			  column_type(T(2) * ((x * z) + (s * y)), T(2) * ((y * z) - (s * x)), T(1) - (T(2) * ((x * x) + (y * y))), T(0)),
			  column_type(T(0), T(0), T(0), T(1)));
		}

		/**
		 * @brief Perspective projection of the frustum.
		 * @param left,right,bottom,top,near,far frustum planes
		 * @param res_left,res_right,res_bottom,res_top,res_near,res_far ranges of the result (defaults: OpenGL clip space)
		 */
		_MSTD_MAT4
		[[nodiscard]] _MSTD_HOST_DEVICE static _MSTD_CONSTEXPR20 mat frustum(const T& left, const T& right, const T& bottom,
		  const T& top, const T& near, const T& far, const T& res_left = static_cast<T>(-1),
		  const T& res_right = static_cast<T>(1), const T& res_bottom = static_cast<T>(-1), const T& res_top = static_cast<T>(1),
		  const T& res_near = static_cast<T>(-1),
		  const T& res_far	= static_cast<T>(1)) noexcept _MSTD_REQUIRES(C == R && C == 4) {
			const T abs_near = std::abs(near), abs_far = std::abs(far);
			const T z_dir  = -((right > left ? T(1) : T(-1)) * (top > bottom ? T(1) : T(-1)));
			const T inv_rl = right == left ? T(0) : (T(1) / (right - left));
			const T inv_tb = top == bottom ? T(0) : (T(1) / (top - bottom));
			const T inv_fn = abs_far == abs_near ? T(0) : (T(1) / (abs_far - abs_near));

			mat res;
			res._values[0][0] = (res_right - res_left) * abs_near * inv_rl;
			res._values[2][0] = ((res_left * right) - (res_right * left)) * z_dir * inv_rl;
			res._values[1][1] = (res_top - res_bottom) * abs_near * inv_tb;
			res._values[2][1] = ((res_bottom * top) - (res_top * bottom)) * z_dir * inv_tb;
			res._values[2][2] = ((res_far * abs_far) - (res_near * abs_near)) * z_dir * inv_fn;
			res._values[3][2] = (res_near - res_far) * abs_near * abs_far * inv_fn;
			res._values[2][3] = z_dir;
			return res;
		}

		/// @brief frustum() with left = -right and bottom = -top.
		_MSTD_MAT4
		[[nodiscard]] _MSTD_HOST_DEVICE static _MSTD_CONSTEXPR20 mat symmetric_frustum(const T& right, const T& top,
		  const T& near, const T& far, const T& res_right = static_cast<T>(1), const T& res_top = static_cast<T>(1),
		  const T& res_near = static_cast<T>(-1),
		  const T& res_far	= static_cast<T>(1)) noexcept _MSTD_REQUIRES(C == R && C == 4) {
			return frustum(-right, right, -top, top, near, far, -res_right, res_right, -res_top, res_top, res_near, res_far);
		}

		/**
		 * @brief Perspective projection.
		 * @param fov field of view in radians
		 * @param aspect width / height
		 * @param near,far clipping planes
		 * @param right_pos_x,top_pos_y directions of X and Y axes
		 * @param horizontal_fov true if fov is horizontal, false if vertical
		 * @param res_right,res_top,res_near,res_far ranges of the result (defaults: OpenGL clip space)
		 */
		_MSTD_MAT4
		[[nodiscard]] _MSTD_HOST_DEVICE static _MSTD_CONSTEXPR20 mat perspective(const T& fov, const T& aspect, const T& near,
		  const T& far, const bool right_pos_x = true, const bool top_pos_y = true, const bool horizontal_fov = true,
		  const T& res_right = static_cast<T>(1), const T& res_top = static_cast<T>(1), const T& res_near = static_cast<T>(-1),
		  const T& res_far = static_cast<T>(1)) noexcept _MSTD_REQUIRES(C == R && C == 4) {
			const T abs_near  = std::abs(near);
			const T half_size = static_cast<T>(std::tan(fov / T(2))) * abs_near;
			const T right	  = horizontal_fov ? half_size : half_size * aspect;
			const T top		  = horizontal_fov ? (aspect == T(0) ? T(0) : half_size / aspect) : half_size;
			return symmetric_frustum(right_pos_x ? right : -right, top_pos_y ? top : -top, abs_near, std::abs(far), res_right,
			  res_top, res_near, res_far);
		}

		/**
		 * @brief Orthographic projection of the box.
		 * @param left,right,bottom,top box planes
		 * @param near,far distances of the planes along the view direction, negative ones are behind the camera
		 * @param res_left,res_right,res_bottom,res_top,res_near,res_far ranges of the result (defaults: OpenGL clip space)
		 */
		_MSTD_MAT4
		[[nodiscard]] _MSTD_HOST_DEVICE static _MSTD_CONSTEXPR20 mat orthographic(const T& left, const T& right, const T& bottom,
		  const T& top, const T& near, const T& far, const T& res_left = static_cast<T>(-1),
		  const T& res_right = static_cast<T>(1), const T& res_bottom = static_cast<T>(-1), const T& res_top = static_cast<T>(1),
		  const T& res_near = static_cast<T>(-1),
		  const T& res_far	= static_cast<T>(1)) noexcept _MSTD_REQUIRES(C == R && C == 4) {
			const T z_dir  = -((right > left ? T(1) : T(-1)) * (top > bottom ? T(1) : T(-1)));
			const T inv_rl = right == left ? T(0) : (T(1) / (right - left));
			const T inv_tb = top == bottom ? T(0) : (T(1) / (top - bottom));
			const T inv_fn = far == near ? T(0) : (T(1) / (far - near));

			mat res;
			res._values[0][0] = (res_right - res_left) * inv_rl;
			res._values[3][0] = ((res_left * right) - (res_right * left)) * inv_rl;
			res._values[1][1] = (res_top - res_bottom) * inv_tb;
			res._values[3][1] = ((res_bottom * top) - (res_top * bottom)) * inv_tb;
			res._values[2][2] = (res_far - res_near) * z_dir * inv_fn;
			res._values[3][2] = ((res_near * far) - (res_far * near)) * inv_fn;
			res._values[3][3] = T(1);
			return res;
		}

		/// @brief orthographic() with left = -right and bottom = -top.
		_MSTD_MAT4
		[[nodiscard]] _MSTD_HOST_DEVICE static _MSTD_CONSTEXPR20 mat symmetric_orthographic(const T& right, const T& top,
		  const T& near, const T& far, const T& res_right = static_cast<T>(1), const T& res_top = static_cast<T>(1),
		  const T& res_near = static_cast<T>(-1),
		  const T& res_far	= static_cast<T>(1)) noexcept _MSTD_REQUIRES(C == R && C == 4) {
			return orthographic(-right, right, -top, top, near, far, -res_right, res_right, -res_top, res_top, res_near, res_far);
		}

		/// @brief Right-handed view matrix, the camera looks along forward (-Z in the view space).
		_MSTD_MAT4
		[[nodiscard]] _MSTD_HOST_DEVICE static _MSTD_CONSTEXPR20 mat view(const vec<3, T>& pos, const vec<3, T>& right,
		  const vec<3, T>& forward, const vec<3, T>& up) noexcept _MSTD_REQUIRES(C == R && C == 4) {
			return mat(column_type(right[0], up[0], -forward[0], T(0)), column_type(right[1], up[1], -forward[1], T(0)),
			  column_type(right[2], up[2], -forward[2], T(0)),
			  column_type(-right.dot(pos), -up.dot(pos), forward.dot(pos), T(1)));
		}

		/// @brief View matrix of a camera at eye_pos looking at look_at_pos.
		_MSTD_MAT4
		[[nodiscard]] _MSTD_HOST_DEVICE static _MSTD_CONSTEXPR20 mat look_at(const vec<3, T>& eye_pos,
		  const vec<3, T>& look_at_pos, const vec<3, T>& world_up) noexcept _MSTD_REQUIRES(C == R && C == 4) {
			const vec<3, T> forward = (look_at_pos - eye_pos).normalized();
			const vec<3, T> right	= forward.cross(world_up).normalized();
			return view(eye_pos, right, forward, right.cross(forward));
		}

#pragma endregion // PREDEFINED_MATRIX_4x4
#pragma endregion // PREDEFINED_SQUARE_MATRIX
#pragma endregion // PREDEFINED

#pragma region PREDEFINED_CHECKS

		/// @brief Checks if every value is zero.
		[[nodiscard]] _MSTD_HOST_DEVICE _MSTD_CONSTEXPR20 bool is_zero() const noexcept { return is_filled_with(T(0)); }

		/// @brief Checks if every value is one.
		[[nodiscard]] _MSTD_HOST_DEVICE _MSTD_CONSTEXPR20 bool is_one() const noexcept { return is_filled_with(T(1)); }

		/// @brief Checks if every value equals value.
		[[nodiscard]] _MSTD_HOST_DEVICE _MSTD_CONSTEXPR20 bool is_filled_with(const T& value) const noexcept {
				for (size_t x = 0; x != C; ++x) {
						if (!_values[x].is_filled_with(value)) { return false; }
				}
			return true;
		}

		/// @brief Checks if the matrix is (approximately) identity.
		_MSTD_SQUARE_MAT
		[[nodiscard]] _MSTD_HOST_DEVICE _MSTD_CONSTEXPR20 bool is_identity() const noexcept _MSTD_REQUIRES(C == R) {
			return is_identity_filled_with(T(1));
		}

		/// @brief Checks if the matrix is (approximately) diagonal with value on the diagonal.
		_MSTD_SQUARE_MAT
		[[nodiscard]] _MSTD_HOST_DEVICE _MSTD_CONSTEXPR20 bool is_identity_filled_with(
		  const T& value
		) const noexcept _MSTD_REQUIRES(C == R) {
			_MSTD_MAT_FOR_EACH(if (is_not_equal(_values[x][y], x == y ? value : T(0))) { return false; })
			return true;
		}

#pragma endregion // PREDEFINED_CHECKS

#pragma region MATRIX_OPERATIONS

		/// @brief Transposed copy.
		[[nodiscard]] _MSTD_HOST_DEVICE _MSTD_CONSTEXPR20 mat<R, C, T> transposed() const noexcept {
			mat<R, C, T> res;
			_MSTD_MAT_FOR_EACH(res[y][x] = _values[x][y])
			return res;
		}

		/// @brief Matrix without the given row and column.
		_MSTD_ENABLE_IF_TEMPLATE(Type = value_type, (C > 1 && R > 1 && std::is_same_v<Type, value_type>))

		[[nodiscard]] _MSTD_HOST_DEVICE _MSTD_CONSTEXPR20 mat<C - 1, R - 1, Type> get_sub_matrix(const size_t row_idx,
		  const size_t col_idx) const noexcept {
			mat<C - 1, R - 1, Type> res;
			_MSTD_MAT_FOR_EACH(if (x != col_idx && y != row_idx) {
				res[x - (x > col_idx ? 1 : 0)][y - (y > row_idx ? 1 : 0)] = _values[x][y];
			})
			return res;
		}

		/// @brief Matrix without the given row.
		_MSTD_ENABLE_IF_TEMPLATE(Type = value_type, (R > 1 && std::is_same_v<Type, value_type>))

		[[nodiscard]] _MSTD_HOST_DEVICE _MSTD_CONSTEXPR20 mat<C, R - 1, Type> get_sub_row_matrix(
		  const size_t row_idx
		) const noexcept {
			mat<C, R - 1, Type> res;
			_MSTD_MAT_FOR_EACH(if (y != row_idx) { res[x][y - (y > row_idx ? 1 : 0)] = _values[x][y]; })
			return res;
		}

		/// @brief Matrix without the given column.
		_MSTD_ENABLE_IF_TEMPLATE(Type = value_type, (C > 1 && std::is_same_v<Type, value_type>))

		[[nodiscard]] _MSTD_HOST_DEVICE _MSTD_CONSTEXPR20 mat<C - 1, R, Type> get_sub_col_matrix(
		  const size_t col_idx
		) const noexcept {
			mat<C - 1, R, Type> res;
				for (size_t x = 0; x != C; ++x) {
						if (x != col_idx) { res[x - (x > col_idx ? 1 : 0)] = _values[x]; }
				}
			return res;
		}

		/// @brief Clamps values to [min_val, max_val].
		_MSTD_HOST_DEVICE _MSTD_CONSTEXPR20 mat& clamp(const T min_val, const T max_val) noexcept {
				for (size_t x = 0; x != C; ++x) { _values[x].clamp(min_val, max_val); }
			return *this;
		}

		/// @brief Clamped copy.
		[[nodiscard]] _MSTD_HOST_DEVICE _MSTD_CONSTEXPR20 mat clamped(const T& min_val, const T& max_val) const noexcept {
			return mat(*this).clamp(min_val, max_val);
		}

		/// @brief Element-wise clamp.
		_MSTD_HOST_DEVICE _MSTD_CONSTEXPR20 mat& clamp(const mat& min_val, const mat& max_val) noexcept {
				for (size_t x = 0; x != C; ++x) { _values[x].clamp(min_val[x], max_val[x]); }
			return *this;
		}

		/// @brief Element-wise clamped copy.
		[[nodiscard]] _MSTD_HOST_DEVICE _MSTD_CONSTEXPR20 mat clamped(const mat& min_val, const mat& max_val) const noexcept {
			return mat(*this).clamp(min_val, max_val);
		}

#pragma region SQUARE_MATRIX_OPERATIONS

		/// @brief Transposes the (square) matrix.
		_MSTD_SQUARE_MAT
		_MSTD_HOST_DEVICE _MSTD_CONSTEXPR20 mat& transpose() noexcept _MSTD_REQUIRES(C == R) {
				for (size_t x = 1; x != C; ++x) {
						for (size_t y = 0; y != x; ++y) {
							const T temp  = _values[x][y];
							_values[x][y] = _values[y][x];
							_values[y][x] = temp;
						}
				}
			return *this;
		}

		/// @brief Determinant (Laplace expansion, by pairs of columns for 4x4).
		_MSTD_SQUARE_MAT
		[[nodiscard]] _MSTD_HOST_DEVICE _MSTD_CONSTEXPR20 T determinant() const noexcept _MSTD_REQUIRES(C == R) {
				if constexpr (R == 1) { return _values[0][0]; }
				else if constexpr (R == 2) { return (_values[0][0] * _values[1][1]) - (_values[0][1] * _values[1][0]); }
				else if constexpr (R == 4) {
					return static_cast<T>((_sub_determinant(0, 0, 1) * _sub_determinant(2, 2, 3)) -
										  (_sub_determinant(0, 0, 2) * _sub_determinant(2, 1, 3)) +
										  (_sub_determinant(0, 0, 3) * _sub_determinant(2, 1, 2)) +
										  (_sub_determinant(0, 1, 2) * _sub_determinant(2, 0, 3)) -
										  (_sub_determinant(0, 1, 3) * _sub_determinant(2, 0, 2)) +
										  (_sub_determinant(0, 2, 3) * _sub_determinant(2, 0, 1)));
				}
				else {
					// Laplace expansion along the first row
					T det = T(0);
						for (size_t x = 0; x != C; ++x) {
								if (_values[x][0] != T(0)) {
									det += (x % 2 == 0 ? T(1) : T(-1)) * _values[x][0] * get_sub_matrix(0, x).determinant();
								}
						}
					return det;
				}
		}

		/// @brief Inverts the matrix (see inverted()).
		_MSTD_SQUARE_MAT
		_MSTD_HOST_DEVICE _MSTD_CONSTEXPR20 mat& invert() noexcept _MSTD_REQUIRES(C == R) { return *this = inverted(); }

		/// @brief Inverse matrix, zero matrix if the matrix is singular.
		_MSTD_SQUARE_MAT
		[[nodiscard]] _MSTD_HOST_DEVICE _MSTD_CONSTEXPR20 mat inverted() const noexcept _MSTD_REQUIRES(C == R) {
			const T det	  = determinant();
			const T inv_d = det == T(0) ? T(0) : T(1) / det;
				if constexpr (R == 1) { return mat(inv_d); }
				else if constexpr (R == 2) {
					return mat(_values[1][1] * inv_d, -_values[0][1] * inv_d, -_values[1][0] * inv_d, _values[0][0] * inv_d);
				}
				else if constexpr (R == 4) {
					// determinants of pairs of rows in the first and the last two columns are shared by the cofactors
					const T a01 = _sub_determinant(0, 0, 1), a02 = _sub_determinant(0, 0, 2), a03 = _sub_determinant(0, 0, 3);
					const T a12 = _sub_determinant(0, 1, 2), a13 = _sub_determinant(0, 1, 3), a23 = _sub_determinant(0, 2, 3);
					const T b01 = _sub_determinant(2, 0, 1), b02 = _sub_determinant(2, 0, 2), b03 = _sub_determinant(2, 0, 3);
					const T b12 = _sub_determinant(2, 1, 2), b13 = _sub_determinant(2, 1, 3), b23 = _sub_determinant(2, 2, 3);
					const auto& [m0, m1, m2, m3] = _values;

					mat res;
					res._values[0] =
					  column_type(_cofactor(m1[1], b23, m1[2], b13, m1[3], b12), -_cofactor(m0[1], b23, m0[2], b13, m0[3], b12),
						_cofactor(m3[1], a23, m3[2], a13, m3[3], a12), -_cofactor(m2[1], a23, m2[2], a13, m2[3], a12));
					res._values[1] =
					  column_type(-_cofactor(m1[0], b23, m1[2], b03, m1[3], b02), _cofactor(m0[0], b23, m0[2], b03, m0[3], b02),
						-_cofactor(m3[0], a23, m3[2], a03, m3[3], a02), _cofactor(m2[0], a23, m2[2], a03, m2[3], a02));
					res._values[2] =
					  column_type(_cofactor(m1[0], b13, m1[1], b03, m1[3], b01), -_cofactor(m0[0], b13, m0[1], b03, m0[3], b01),
						_cofactor(m3[0], a13, m3[1], a03, m3[3], a01), -_cofactor(m2[0], a13, m2[1], a03, m2[3], a01));
					res._values[3] =
					  column_type(-_cofactor(m1[0], b12, m1[1], b02, m1[2], b01), _cofactor(m0[0], b12, m0[1], b02, m0[2], b01),
						-_cofactor(m3[0], a12, m3[1], a02, m3[2], a01), _cofactor(m2[0], a12, m2[1], a02, m2[2], a01));
					return res *= inv_d;
				}
				else {
					mat res;
					_MSTD_MAT_FOR_EACH(res._values[x][y] =
										 ((x + y) % 2 == 0 ? T(1) : T(-1)) * get_sub_matrix(x, y).determinant() * inv_d)
					return res;
				}
		}

#pragma endregion // SQUARE_MATRIX_OPERATIONS
#pragma endregion // MATRIX_OPERATIONS

#pragma region OPERATORS

		/// @brief Element-wise addition.
		_MSTD_HOST_DEVICE _MSTD_CONSTEXPR20 mat& operator+=(const mat& other) noexcept {
				for (size_t x = 0; x != C; ++x) { _values[x] += other._values[x]; }
			return *this;
		}

		/// @brief Element-wise subtraction.
		_MSTD_HOST_DEVICE _MSTD_CONSTEXPR20 mat& operator-=(const mat& other) noexcept {
				for (size_t x = 0; x != C; ++x) { _values[x] -= other._values[x]; }
			return *this;
		}

		/// @brief Element-wise sum.
		[[nodiscard]] _MSTD_HOST_DEVICE _MSTD_CONSTEXPR20 mat operator+(const mat& other) const noexcept {
			return mat(*this) += other;
		}

		/// @brief Element-wise difference.
		[[nodiscard]] _MSTD_HOST_DEVICE _MSTD_CONSTEXPR20 mat operator-(const mat& other) const noexcept {
			return mat(*this) -= other;
		}

		/// @brief Adds a scalar to every value.
		/// @{
		_MSTD_MAT_SCALAR_OPERATOR(+, +=)
		/// @}
		/// @brief Subtracts a scalar from every value.
		/// @{
		_MSTD_MAT_SCALAR_OPERATOR(-, -=)
		/// @}
		/// @brief Multiplies every value by a scalar.
		/// @{
		_MSTD_MAT_SCALAR_OPERATOR(*, *=)
		/// @}

		/// @brief Divides every value by a scalar, division by zero leaves the matrix unchanged.
		_MSTD_HOST_DEVICE _MSTD_CONSTEXPR20 mat& operator/=(const T other) noexcept {
				for (size_t x = 0; x != C; ++x) { _values[x] /= other; }
			return *this;
		}

		/// @brief Matrix divided by a scalar (see operator/=).
		[[nodiscard]] _MSTD_HOST_DEVICE _MSTD_CONSTEXPR20 mat operator/(const T& other) const noexcept {
			return mat(*this) /= other;
		}

		/// @brief Matrix product.
		template<size_t OC>
		[[nodiscard]] _MSTD_HOST_DEVICE _MSTD_CONSTEXPR20 mat<OC, R, T> operator*(const mat<OC, C, T>& other) const noexcept {
			mat<OC, R, T> res;
				for (size_t x = 0; x != OC; ++x) { res[x] = *this * other[x]; }
			return res;
		}

		/// @brief Matrix times column vector.
		[[nodiscard]] _MSTD_HOST_DEVICE _MSTD_CONSTEXPR20 column_type operator*(const row_type& other) const noexcept {
			column_type res;
				for (size_t x = 0; x != C; ++x) { res += _values[x] * other[x]; }
			return res;
		}

		/// @brief Scalar times matrix.
		[[nodiscard]] friend _MSTD_HOST_DEVICE _MSTD_CONSTEXPR20 mat operator*(const T& other, const mat& matrix) noexcept {
			return matrix * other;
		}

		/// @brief Copy of the matrix.
		[[nodiscard]] _MSTD_HOST_DEVICE _MSTD_CONSTEXPR20 mat operator+() const noexcept { return *this; }

		/// @brief Negated matrix.
		[[nodiscard]] _MSTD_HOST_DEVICE _MSTD_CONSTEXPR20 mat operator-() const noexcept { return *this * T(-1); }

		/// @brief Adds one to every value.
		_MSTD_HOST_DEVICE _MSTD_CONSTEXPR20 mat& operator++() noexcept { return *this += T(1); }

		/// @brief Subtracts one from every value.
		_MSTD_HOST_DEVICE _MSTD_CONSTEXPR20 mat& operator--() noexcept { return *this -= T(1); }

		/// @brief Exact comparison, matrices of different sizes are never equal.
		template<size_t OC, size_t OR>
		[[nodiscard]] _MSTD_HOST_DEVICE _MSTD_CONSTEXPR20 bool operator==(const mat<OC, OR, T>& other) const noexcept {
				if constexpr (OC != C || OR != R) { return false; }
				else {
						for (size_t x = 0; x != C; ++x) {
								if (_values[x] != other[x]) { return false; }
						}
					return true;
				}
		}

		/// @brief Negation of operator==.
		template<size_t OC, size_t OR>
		[[nodiscard]] _MSTD_HOST_DEVICE _MSTD_CONSTEXPR20 bool operator!=(const mat<OC, OR, T>& other) const noexcept {
			return !(*this == other);
		}

		/// @brief Pointer to values in column-major order.
		[[nodiscard]] _MSTD_HOST_DEVICE constexpr const T* data() const noexcept { return _values[0].data(); }

		/// @brief Pointer to values in column-major order.
		[[nodiscard]] _MSTD_HOST_DEVICE constexpr T* data() noexcept { return _values[0].data(); }

		/// @brief Pointer to values in column-major order (explicit, see vec).
		[[nodiscard]] _MSTD_HOST_DEVICE constexpr explicit operator const T*() const noexcept { return data(); }

		/// @brief Column at index (unchecked).
		[[nodiscard]] _MSTD_HOST_DEVICE constexpr column_type& operator[](const size_t column) noexcept {
			return _values[column];
		}

		/// @brief Column at index (unchecked).
		[[nodiscard]] _MSTD_HOST_DEVICE constexpr const column_type& operator[](const size_t column) const noexcept {
			return _values[column];
		}

		/// @brief Column I for structured bindings, e.g. auto [c0, c1, c2] = m;
		/// @{
		template<size_t I>
		[[nodiscard]] _MSTD_HOST_DEVICE constexpr column_type& get() & noexcept {
			static_assert(I < C,
			  _MSTD_STATIC_ASSERT_MESSAGE("column index out of range", utils::static_message("column index ")
																		 .append(I)
																		 .append(" out of range of a matrix of ")
																		 .append(C)
																		 .append(" columns")));
			return _values[I];
		}

		template<size_t I>
		[[nodiscard]] _MSTD_HOST_DEVICE constexpr const column_type& get() const& noexcept {
			static_assert(I < C,
			  _MSTD_STATIC_ASSERT_MESSAGE("column index out of range", utils::static_message("column index ")
																		 .append(I)
																		 .append(" out of range of a matrix of ")
																		 .append(C)
																		 .append(" columns")));
			return _values[I];
		}

		template<size_t I>
		[[nodiscard]] _MSTD_HOST_DEVICE constexpr column_type&& get() && noexcept {
			static_assert(I < C,
			  _MSTD_STATIC_ASSERT_MESSAGE("column index out of range", utils::static_message("column index ")
																		 .append(I)
																		 .append(" out of range of a matrix of ")
																		 .append(C)
																		 .append(" columns")));
			return std::move(_values[I]);
		}

		template<size_t I>
		[[nodiscard]] _MSTD_HOST_DEVICE constexpr const column_type&& get() const&& noexcept {
			static_assert(I < C,
			  _MSTD_STATIC_ASSERT_MESSAGE("column index out of range", utils::static_message("column index ")
																		 .append(I)
																		 .append(" out of range of a matrix of ")
																		 .append(C)
																		 .append(" columns")));
			return std::move(_values[I]);
		}

		/// @}

#if _MSTD_HAS_MULTIDIMENSIONAL_SUBSCRIPT
		/// @brief Value at column and row (C++23, unchecked).
		[[nodiscard]] _MSTD_HOST_DEVICE constexpr T& operator[](const size_t column, const size_t row) noexcept {
			return _values[column][row];
		}

		/// @brief Value at column and row (C++23, unchecked).
		[[nodiscard]] _MSTD_HOST_DEVICE constexpr const T& operator[](const size_t column, const size_t row) const noexcept {
			return _values[column][row];
		}
#endif

		/// @brief Writes the matrix row by row with aligned columns, numbers have the format of the stream.
		friend std::ostream& operator<<(std::ostream& str, const mat& matrix) {
			// characters are written as numbers
			const auto value_at = [&matrix](const size_t x, const size_t y) {
				return static_cast<utils::format_value_t<T>>(matrix[x][y]);
			};
			size_t cell_width = 0;
			_MSTD_MAT_FOR_EACH(std::ostringstream oss; oss.copyfmt(str); oss.width(0); oss << value_at(x, y);
			  cell_width = utils::max(cell_width, oss.str().size()))

				for (size_t y = 0; y != R; ++y) {
					str << (R == 1 ? '[' : (y == 0 ? '/' : (y == R - 1 ? '\\' : '|'))) << ' ';
						for (size_t x = 0; x != C; ++x) {
							str << std::setw(static_cast<int>(cell_width)) << value_at(x, y) << ' ';
						}
					str << (R == 1 ? ']' : (y == 0 ? '\\' : (y == R - 1 ? '/' : '|')));
						if (y != R - 1) { str << '\n'; }
				}
			return str;
		}

#pragma region SQUARE_MATRIX_OPERATORS

		/// @brief Multiplies by a square matrix.
		_MSTD_SQUARE_MAT
		_MSTD_HOST_DEVICE _MSTD_CONSTEXPR20 mat& operator*=(const mat& other) noexcept _MSTD_REQUIRES(C == R) {
			return *this = *this * other;
		}

		/// @brief Multiplies by the inverse of a square matrix.
		_MSTD_SQUARE_MAT
		_MSTD_HOST_DEVICE _MSTD_CONSTEXPR20 mat& operator/=(const mat& other) noexcept _MSTD_REQUIRES(C == R) {
			return *this *= other.inverted();
		}

		/// @brief Product with the inverse of a square matrix.
		_MSTD_SQUARE_MAT
		[[nodiscard]] _MSTD_HOST_DEVICE _MSTD_CONSTEXPR20 mat operator/(const mat& other) const noexcept _MSTD_REQUIRES(C == R) {
			return mat(*this) /= other;
		}

#pragma endregion // SQUARE_MATRIX_OPERATORS
#pragma endregion // OPERATORS
	};

#pragma region EXTRA_OPERATIONS

	/// @brief Values clamped to [min_val, max_val].
	template<size_t C, size_t R, class T>
	[[nodiscard]] _MSTD_HOST_DEVICE _MSTD_CONSTEXPR20 mat<C, R, T> clamp(const mat<C, R, T>& a, const T& min_val,
	  const T& max_val) noexcept {
		return a.clamped(min_val, max_val);
	}

	/// @brief Element-wise clamp.
	template<size_t C, size_t R, class T>
	[[nodiscard]] _MSTD_HOST_DEVICE _MSTD_CONSTEXPR20 mat<C, R, T> clamp(const mat<C, R, T>& a, const mat<C, R, T>& min_val,
	  const mat<C, R, T>& max_val) noexcept {
		return a.clamped(min_val, max_val);
	}

	/// @brief Loads a matrix through the read-only data cache in device code (see mstd::ldg).
	template<size_t C, size_t R, class T>
	[[nodiscard]] _MSTD_HOST_DEVICE mat<C, R, T> ldg(const mat<C, R, T>* ptr) noexcept {
		mat<C, R, T> res;
			for (size_t i = 0; i != C; ++i) { res[i] = ldg(&(*ptr)[i]); }
		return res;
	}

#pragma endregion // EXTRA_OPERATIONS
} // namespace mstd

/// @}

#undef _MSTD_MAT_FOR_EACH
#undef _MSTD_MAT_SCALAR_OPERATOR
#undef _MSTD_SQUARE_MAT
#undef _MSTD_MAT3
#undef _MSTD_MAT4

#pragma pop_macro("far")
#pragma pop_macro("near")

// in a module purview (see the .mpp files) they are defined by the module unit
#ifndef _MSTD_SPECIALIZATIONS_IN_MODULE_PURVIEW
#include <mstd/mat_specializations.hpp>
#endif
#endif
