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
	#define _MSTD_MAT_SCALAR_OPERATOR(op, compound_op)                                                     \
		_MSTD_HOST_DEVICE _MSTD_CONSTEXPR20 mat& operator compound_op(const T& other) noexcept {           \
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

		/// @brief Copies values column by column from a table with rowsNum values in a column.
		template<class OT>
		_MSTD_HOST_DEVICE _MSTD_CONSTEXPR20 void _copy_values_from(const OT* values, const size_t columnsNum,
		  const size_t rowsNum) noexcept {
				for (size_t x = 0; x != (columnsNum < C ? columnsNum : C); ++x) {
					_values[x] = column_type(values + (x * rowsNum), rowsNum);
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

		/// @brief Matrix from a table of columnsNum columns with rowsNum values each.
	#if _MSTD_HAS_CXX20
		template<arithmetic OT>
	#else
		template<class OT, std::enable_if_t<std::is_arithmetic_v<OT>, bool> = true>
	#endif
		_MSTD_HOST_DEVICE _MSTD_CONSTEXPR20 mat(const OT* values, const size_t columnsNum, const size_t rowsNum) noexcept {
			_copy_values_from(values, columnsNum, rowsNum);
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

		/// @brief Matrix from values in column-major order, missing values are zero.
	#if _MSTD_HAS_CXX20
		template<arithmetic... Ts>
		requires (sizeof...(Ts) > 0 && sizeof...(Ts) <= C * R)
	#else
		template<class... Ts,
		  std::enable_if_t<(sizeof...(Ts) > 0 && sizeof...(Ts) <= C * R && are_arithmetic_v<Ts...>), bool> = true>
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
		_MSTD_HOST_DEVICE _MSTD_CONSTEXPR20 mat(const vec<VN, OT>* columnsValues, const size_t count) noexcept {
				for (size_t x = 0; x != (count < C ? count : C); ++x) { _values[x] = column_type(columnsValues[x]); }
		}

		/// @brief Matrix from an array of column vectors.
	#if _MSTD_HAS_CXX20
		template<size_t N, size_t VN, arithmetic OT>
	#else
		template<size_t N, size_t VN, class OT, std::enable_if_t<std::is_arithmetic_v<OT>, bool> = true>
	#endif
		_MSTD_HOST_DEVICE _MSTD_CONSTEXPR20 mat(const vec<VN, OT> (&columnsValues)[N]) noexcept : mat(&columnsValues[0], N) {
		}

		/// @brief Matrix from column vectors, missing columns are zero.
	#if _MSTD_HAS_CXX20
		template<size_t VN, arithmetic... Ts>
		requires (sizeof...(Ts) > 0 && sizeof...(Ts) <= C)
	#else
		template<size_t VN, class... Ts,
		  std::enable_if_t<(sizeof...(Ts) > 0 && sizeof...(Ts) <= C && are_arithmetic_v<Ts...>), bool> = true>
	#endif
		_MSTD_HOST_DEVICE _MSTD_CONSTEXPR20 mat(const vec<VN, Ts>&... columnsValues) noexcept
			: _values { column_type(columnsValues)... } {
		}

		/// @brief Matrix from a matrix of other size or type, missing values are zero.
	#if _MSTD_HAS_CXX20
		template<size_t OC, size_t OR, arithmetic OT>
		requires (OC != C || OR != R || !std::is_same_v<OT, T>)
	#else
		template<size_t OC, size_t OR, class OT,
		  std::enable_if_t<(OC != C || OR != R || !std::is_same_v<OT, T>) && std::is_arithmetic_v<OT>, bool> = true>
	#endif
		_MSTD_HOST_DEVICE _MSTD_CONSTEXPR20 mat(const mat<OC, OR, OT>& other) noexcept {
				for (size_t x = 0; x != (OC < C ? OC : C); ++x) { _values[x] = column_type(other[x]); }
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

		/// @brief Diagonal matrix with value on the diagonal.
		_MSTD_SQUARE_MAT
		[[nodiscard]] _MSTD_HOST_DEVICE static _MSTD_CONSTEXPR20 mat fill_identity(const T& value) noexcept _MSTD_REQUIRES(C ==
																														   R) {
			mat res;
				for (size_t i = 0; i != C; ++i) { res._values[i][i] = value; }
			return res;
		}

		/// @brief Translation matrix.
		_MSTD_ENABLE_IF_TEMPLATE(Type = value_type, (C == R && R > 1 && std::is_same_v<Type, value_type>))

		[[nodiscard]] _MSTD_HOST_DEVICE static _MSTD_CONSTEXPR20 mat translation(
		  const vec<R - 1, Type>& transVec
		) noexcept _MSTD_REQUIRES(C == R && R > 1) {
			mat res			   = identity();
			res._values[C - 1] = column_type(transVec, T(1));
			return res;
		}

		/// @brief Scale matrix with factors on the diagonal.
		_MSTD_ENABLE_IF_TEMPLATE(Type = value_type, (C == R && R > 1 && std::is_same_v<Type, value_type>))

		[[nodiscard]] _MSTD_HOST_DEVICE static _MSTD_CONSTEXPR20 mat scale(
		  const vec<R - 1, Type>& scaleVec
		) noexcept _MSTD_REQUIRES(C == R && R > 1) {
			mat res = fill_identity(T(1));
				for (size_t i = 0; i != R - 1; ++i) { res._values[i][i] = scaleVec[i]; }
			return res;
		}

		/// @brief Uniform scale matrix.
		_MSTD_SQUARE_MAT
		[[nodiscard]] _MSTD_HOST_DEVICE static _MSTD_CONSTEXPR20 mat scale(const T& scaleFactor) noexcept _MSTD_REQUIRES(C == R) {
			return fill_identity(scaleFactor);
		}

	#pragma region PREDEFINED_MATRIX_3x3

		/// @brief Maps the rectangle [left, right] x [top, bottom] to [0, width] x [0, height] (3x3).
		_MSTD_MAT3
		[[nodiscard]] _MSTD_HOST_DEVICE static _MSTD_CONSTEXPR20 mat screen(const T& left, const T& right, const T& bottom,
		  const T& top, const T& width, const T& height) noexcept _MSTD_REQUIRES(C == R && C == 3) {
			const T invBt = T(1) / (bottom - top);
			const T invRl = T(1) / (right - left);

			mat res;
			res._values[0][0] = width * invRl;
			res._values[2][0] = -width * left * invRl;
			res._values[1][1] = height * invBt;
			res._values[2][1] = -height * top * invBt;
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
			const auto [sinA, cosA] = utils::sin_cos(radians);
			return mat(column_type(T(1), T(0), T(0), T(0)), column_type(T(0), cosA, sinA, T(0)),
			  column_type(T(0), -sinA, cosA, T(0)), column_type(T(0), T(0), T(0), T(1)));
		}

		/// @brief Rotation around the Y axis.
		_MSTD_MAT4
		[[nodiscard]] _MSTD_HOST_DEVICE static _MSTD_CONSTEXPR20 mat rot_y(const T& radians) noexcept _MSTD_REQUIRES(C == R &&
																													 C == 4) {
			const auto [sinA, cosA] = utils::sin_cos(radians);
			return mat(column_type(cosA, T(0), -sinA, T(0)), column_type(T(0), T(1), T(0), T(0)),
			  column_type(sinA, T(0), cosA, T(0)), column_type(T(0), T(0), T(0), T(1)));
		}

		/// @brief Rotation around the Z axis.
		_MSTD_MAT4
		[[nodiscard]] _MSTD_HOST_DEVICE static _MSTD_CONSTEXPR20 mat rot_z(const T& radians) noexcept _MSTD_REQUIRES(C == R &&
																													 C == 4) {
			const auto [sinA, cosA] = utils::sin_cos(radians);
			return mat(column_type(cosA, sinA, T(0), T(0)), column_type(-sinA, cosA, T(0), T(0)),
			  column_type(T(0), T(0), T(1), T(0)), column_type(T(0), T(0), T(0), T(1)));
		}

		/// @brief Rotation around the axis, same as rot(quat::rotation(axis, radians)).
		_MSTD_MAT4
		[[nodiscard]] _MSTD_HOST_DEVICE static _MSTD_CONSTEXPR20 mat rot(const vec<R - 1, Type>& axis,
		  const T& radians) noexcept _MSTD_REQUIRES(C == R && C == 4) {
			const auto [sinA, cosA] = utils::sin_cos(radians);
			const T t				= T(1) - cosA;
			const vec<R - 1, T> n	= axis.normalized();
			const T x = n[0], y = n[1], z = n[2];
			return mat(column_type(cosA + (x * x * t), (x * y * t) + (z * sinA), (x * z * t) - (y * sinA), T(0)),
			  column_type((x * y * t) - (z * sinA), cosA + (y * y * t), (y * z * t) + (x * sinA), T(0)),
			  column_type((x * z * t) + (y * sinA), (y * z * t) - (x * sinA), cosA + (z * z * t), T(0)),
			  column_type(T(0), T(0), T(0), T(1)));
		}

		/// @brief Rotation matrix of the quaternion.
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
		 * @param resLeft,resRight,resBottom,resTop,resNear,resFar ranges of the result (defaults: OpenGL clip space)
		 */
		_MSTD_MAT4
		[[nodiscard]] _MSTD_HOST_DEVICE static _MSTD_CONSTEXPR20 mat frustum(const T& left, const T& right, const T& bottom,
		  const T& top, const T& near, const T& far, const T& resLeft = T(-1), const T& resRight = T(1),
		  const T& resBottom = T(-1), const T& resTop = T(1), const T& resNear = T(-1),
		  const T& resFar = T(1)) noexcept _MSTD_REQUIRES(C == R && C == 4) {
			const T absNear = std::abs(near), absFar = std::abs(far);
			const T zDir  = -((right > left ? T(1) : T(-1)) * (top > bottom ? T(1) : T(-1)));
			const T invRl = right == left ? T(0) : (T(1) / (right - left));
			const T invTb = top == bottom ? T(0) : (T(1) / (top - bottom));
			const T invFn = absFar == absNear ? T(0) : (T(1) / (absFar - absNear));

			mat res;
			res._values[0][0] = (resRight - resLeft) * absNear * invRl;
			res._values[2][0] = ((resLeft * right) - (resRight * left)) * zDir * invRl;
			res._values[1][1] = (resTop - resBottom) * absNear * invTb;
			res._values[2][1] = ((resBottom * top) - (resTop * bottom)) * zDir * invTb;
			res._values[2][2] = ((resFar * absFar) - (resNear * absNear)) * zDir * invFn;
			res._values[3][2] = (resNear - resFar) * absNear * absFar * invFn;
			res._values[2][3] = zDir;
			return res;
		}

		/// @brief frustum() with left = -right and bottom = -top.
		_MSTD_MAT4
		[[nodiscard]] _MSTD_HOST_DEVICE static _MSTD_CONSTEXPR20 mat symmetric_frustum(const T& right, const T& top,
		  const T& near, const T& far, const T& resRight = T(1), const T& resTop = T(1), const T& resNear = T(-1),
		  const T& resFar = T(1)) noexcept _MSTD_REQUIRES(C == R && C == 4) {
			return frustum(-right, right, -top, top, near, far, -resRight, resRight, -resTop, resTop, resNear, resFar);
		}

		/**
		 * @brief Perspective projection.
		 * @param fov field of view in radians
		 * @param aspect width / height
		 * @param near,far clipping planes
		 * @param rightPosX,topPosY directions of X and Y axes
		 * @param horizontalFov true if fov is horizontal, false if vertical
		 * @param resRight,resTop,resNear,resFar ranges of the result (defaults: OpenGL clip space)
		 */
		_MSTD_MAT4
		[[nodiscard]] _MSTD_HOST_DEVICE static _MSTD_CONSTEXPR20 mat perspective(const T& fov, const T& aspect, const T& near,
		  const T& far, const bool rightPosX = true, const bool topPosY = true, const bool horizontalFov = true,
		  const T& resRight = T(1), const T& resTop = T(1), const T& resNear = T(-1),
		  const T& resFar = T(1)) noexcept _MSTD_REQUIRES(C == R && C == 4) {
			const T absNear	 = std::abs(near);
			const T halfSize = static_cast<T>(std::tan(fov / T(2))) * absNear;
			const T right	 = horizontalFov ? halfSize : halfSize * aspect;
			const T top		 = horizontalFov ? (aspect == T(0) ? T(0) : halfSize / aspect) : halfSize;
			return symmetric_frustum(rightPosX ? right : -right, topPosY ? top : -top, absNear, std::abs(far), resRight, resTop,
			  resNear, resFar);
		}

		/**
		 * @brief Orthographic projection of the box.
		 * @param left,right,bottom,top,near,far box planes
		 * @param resLeft,resRight,resBottom,resTop,resNear,resFar ranges of the result (defaults: OpenGL clip space)
		 */
		_MSTD_MAT4
		[[nodiscard]] _MSTD_HOST_DEVICE static _MSTD_CONSTEXPR20 mat orthographic(const T& left, const T& right, const T& bottom,
		  const T& top, const T& near, const T& far, const T& resLeft = T(-1), const T& resRight = T(1),
		  const T& resBottom = T(-1), const T& resTop = T(1), const T& resNear = T(-1),
		  const T& resFar = T(1)) noexcept _MSTD_REQUIRES(C == R && C == 4) {
			const T absNear = std::abs(near), absFar = std::abs(far);
			const T zDir  = -((right > left ? T(1) : T(-1)) * (top > bottom ? T(1) : T(-1)));
			const T invRl = right == left ? T(0) : (T(1) / (right - left));
			const T invTb = top == bottom ? T(0) : (T(1) / (top - bottom));
			const T invFn = absFar == absNear ? T(0) : (T(1) / (absFar - absNear));

			mat res;
			res._values[0][0] = (resRight - resLeft) * invRl;
			res._values[3][0] = ((resLeft * right) - (resRight * left)) * invRl;
			res._values[1][1] = (resTop - resBottom) * invTb;
			res._values[3][1] = ((resBottom * top) - (resTop * bottom)) * invTb;
			res._values[2][2] = (resFar - resNear) * zDir * invFn;
			res._values[3][2] = ((resNear * absFar) - (resFar * absNear)) * invFn;
			res._values[3][3] = T(1);
			return res;
		}

		/// @brief orthographic() with left = -right and bottom = -top.
		_MSTD_MAT4
		[[nodiscard]] _MSTD_HOST_DEVICE static _MSTD_CONSTEXPR20 mat symmetric_orthographic(const T& right, const T& top,
		  const T& near, const T& far, const T& resRight = T(1), const T& resTop = T(1), const T& resNear = T(-1),
		  const T& resFar = T(1)) noexcept _MSTD_REQUIRES(C == R && C == 4) {
			return orthographic(-right, right, -top, top, near, far, -resRight, resRight, -resTop, resTop, resNear, resFar);
		}

		/// @brief Right-handed view matrix, the camera looks at -forward.
		_MSTD_MAT4
		[[nodiscard]] _MSTD_HOST_DEVICE static _MSTD_CONSTEXPR20 mat view(const vec<3, T>& pos, const vec<3, T>& right,
		  const vec<3, T>& forward, const vec<3, T>& up) noexcept _MSTD_REQUIRES(C == R && C == 4) {
			return mat(column_type(right[0], up[0], -forward[0], T(0)), column_type(right[1], up[1], -forward[1], T(0)),
			  column_type(right[2], up[2], -forward[2], T(0)),
			  column_type(-right.dot(pos), -up.dot(pos), forward.dot(pos), T(1)));
		}

		/// @brief View matrix of a camera at eyePos looking at lookAtPos.
		_MSTD_MAT4
		[[nodiscard]] _MSTD_HOST_DEVICE static _MSTD_CONSTEXPR20 mat look_at(const vec<3, T>& eyePos, const vec<3, T>& lookAtPos,
		  const vec<3, T>& worldUp) noexcept _MSTD_REQUIRES(C == R && C == 4) {
			const vec<3, T> forward = (lookAtPos - eyePos).normalized();
			const vec<3, T> right	= forward.cross(worldUp).normalized();
			return view(eyePos, right, forward, right.cross(forward));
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

		[[nodiscard]] _MSTD_HOST_DEVICE _MSTD_CONSTEXPR20 mat<C - 1, R - 1, Type> get_sub_matrix(const size_t rowIdx,
		  const size_t colIdx) const noexcept {
			mat<C - 1, R - 1, Type> res;
			_MSTD_MAT_FOR_EACH(if (x != colIdx && y != rowIdx) {
				res[x - (x > colIdx ? 1 : 0)][y - (y > rowIdx ? 1 : 0)] = _values[x][y];
			})
			return res;
		}

		/// @brief Matrix without the given row.
		_MSTD_ENABLE_IF_TEMPLATE(Type = value_type, (R > 1 && std::is_same_v<Type, value_type>))

		[[nodiscard]] _MSTD_HOST_DEVICE _MSTD_CONSTEXPR20 mat<C, R - 1, Type> get_sub_row_matrix(
		  const size_t rowIdx
		) const noexcept {
			mat<C, R - 1, Type> res;
			_MSTD_MAT_FOR_EACH(if (y != rowIdx) { res[x][y - (y > rowIdx ? 1 : 0)] = _values[x][y]; })
			return res;
		}

		/// @brief Matrix without the given column.
		_MSTD_ENABLE_IF_TEMPLATE(Type = value_type, (C > 1 && std::is_same_v<Type, value_type>))

		[[nodiscard]] _MSTD_HOST_DEVICE _MSTD_CONSTEXPR20 mat<C - 1, R, Type> get_sub_col_matrix(
		  const size_t colIdx
		) const noexcept {
			mat<C - 1, R, Type> res;
				for (size_t x = 0; x != C; ++x) {
						if (x != colIdx) { res[x - (x > colIdx ? 1 : 0)] = _values[x]; }
				}
			return res;
		}

		/// @brief Clamps values to [minVal, maxVal].
		_MSTD_HOST_DEVICE _MSTD_CONSTEXPR20 mat& clamp(const T& minVal, const T& maxVal) noexcept {
				for (size_t x = 0; x != C; ++x) { _values[x].clamp(minVal, maxVal); }
			return *this;
		}

		/// @brief Clamped copy.
		[[nodiscard]] _MSTD_HOST_DEVICE _MSTD_CONSTEXPR20 mat clamped(const T& minVal, const T& maxVal) const noexcept {
			return mat(*this).clamp(minVal, maxVal);
		}

		/// @brief Element-wise clamp.
		_MSTD_HOST_DEVICE _MSTD_CONSTEXPR20 mat& clamp(const mat& minVal, const mat& maxVal) noexcept {
				for (size_t x = 0; x != C; ++x) { _values[x].clamp(minVal[x], maxVal[x]); }
			return *this;
		}

		/// @brief Element-wise clamped copy.
		[[nodiscard]] _MSTD_HOST_DEVICE _MSTD_CONSTEXPR20 mat clamped(const mat& minVal, const mat& maxVal) const noexcept {
			return mat(*this).clamp(minVal, maxVal);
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

		/// @brief Determinant (Laplace expansion).
		_MSTD_SQUARE_MAT
		[[nodiscard]] _MSTD_HOST_DEVICE _MSTD_CONSTEXPR20 T determinant() const noexcept _MSTD_REQUIRES(C == R) {
				if constexpr (R == 1) { return _values[0][0]; }
				else if constexpr (R == 2) { return (_values[0][0] * _values[1][1]) - (_values[0][1] * _values[1][0]); }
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
			const T det	 = determinant();
			const T invD = det == T(0) ? T(0) : T(1) / det;
				if constexpr (R == 1) { return mat(invD); }
				else if constexpr (R == 2) {
					return mat(_values[1][1] * invD, -_values[0][1] * invD, -_values[1][0] * invD, _values[0][0] * invD);
				}
				else {
					mat res;
					_MSTD_MAT_FOR_EACH(res._values[x][y] =
										 ((x + y) % 2 == 0 ? T(1) : T(-1)) * get_sub_matrix(x, y).determinant() * invD)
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
		_MSTD_HOST_DEVICE _MSTD_CONSTEXPR20 mat& operator/=(const T& other) noexcept {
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

		/// @brief Pointer to values in column-major order.
		[[nodiscard]] _MSTD_HOST_DEVICE constexpr operator const T*() const noexcept { return data(); }

		/// @brief Column at index (unchecked).
		[[nodiscard]] _MSTD_HOST_DEVICE constexpr column_type& operator[](const size_t column) noexcept {
			return _values[column];
		}

		/// @brief Column at index (unchecked).
		[[nodiscard]] _MSTD_HOST_DEVICE constexpr const column_type& operator[](const size_t column) const noexcept {
			return _values[column];
		}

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

		/// @brief Writes the matrix row by row with aligned columns.
		friend std::ostream& operator<<(std::ostream& str, const mat& matrix) {
			size_t cellWidth = 0;
			_MSTD_MAT_FOR_EACH(std::ostringstream oss; oss << matrix[x][y]; cellWidth = utils::max(cellWidth, oss.str().size()))

				for (size_t y = 0; y != R; ++y) {
					str << (R == 1 ? '[' : (y == 0 ? '/' : (y == R - 1 ? '\\' : '|'))) << ' ';
						for (size_t x = 0; x != C; ++x) { str << std::setw(static_cast<int>(cellWidth)) << matrix[x][y] << ' '; }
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

	/// @brief Values clamped to [minVal, maxVal].
	template<size_t C, size_t R, class T>
	[[nodiscard]] _MSTD_HOST_DEVICE _MSTD_CONSTEXPR20 mat<C, R, T> clamp(const mat<C, R, T>& a, const T& minVal,
	  const T& maxVal) noexcept {
		return a.clamped(minVal, maxVal);
	}

	/// @brief Element-wise clamp.
	template<size_t C, size_t R, class T>
	[[nodiscard]] _MSTD_HOST_DEVICE _MSTD_CONSTEXPR20 mat<C, R, T> clamp(const mat<C, R, T>& a, const mat<C, R, T>& minVal,
	  const mat<C, R, T>& maxVal) noexcept {
		return a.clamped(minVal, maxVal);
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

/// @brief Hash of a matrix (combined hashes of columns).
template<size_t C, size_t R, class T>
struct std::hash<mstd::mat<C, R, T>> {
	/// @brief Hash of the matrix.
	size_t operator()(const mstd::mat<C, R, T>& matrix) const {
		size_t seed = 0;
			for (size_t x = 0; x != C; ++x) { mstd::hash_append(seed, matrix[x]); }
		return seed;
	}
};

/// @brief Formats a matrix row by row as [[row 0], [row 1], ...], the format specification is applied to every value.
template<size_t C, size_t R, class T, class Char>
struct fmt::formatter<mstd::mat<C, R, T>, Char> : formatter<mstd::vec<C, T>, Char> {
	/// @brief Writes the matrix.
	template<class FormatContext>
	auto format(const mstd::mat<C, R, T>& matrix, FormatContext& ctx) const -> decltype(ctx.out()) {
		auto out = ctx.out();
		*out++	 = '[';
			for (size_t y = 0; y != R; ++y) {
					if (y != 0) {
						*out++ = ',';
						*out++ = ' ';
					}
				mstd::vec<C, T> row;
					for (size_t x = 0; x != C; ++x) { row[x] = matrix[x][y]; }
				ctx.advance_to(out);
				out = formatter<mstd::vec<C, T>, Char>::format(row, ctx);
			}
		*out++ = ']';
		return out;
	}
};

/// @}

	#undef _MSTD_MAT_FOR_EACH
	#undef _MSTD_MAT_SCALAR_OPERATOR
	#undef _MSTD_SQUARE_MAT
	#undef _MSTD_MAT3
	#undef _MSTD_MAT4

	#pragma pop_macro("far")
	#pragma pop_macro("near")
#endif
