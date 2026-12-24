/*
 * mstd - Maipa's Standard Library
 *
 * Licensed under the BSD 3-Clause License with Attribution Requirement.
 * See the LICENSE file for details: https://github.com/MAIPA01/mstd/blob/main/LICENSE
 *
 * Copyright (c) 2025, Patryk Antosik (MAIPA01)
 */

// std::hash and fmt::formatter of mat are in a separate header, so modules can define them in their purview
#pragma once
#ifndef _MSTD_MAT_SPECIALIZATIONS_HPP_
#define _MSTD_MAT_SPECIALIZATIONS_HPP_

// in a module purview (see the .mpp files) the headers are already included in the global module fragment, an
// #include there would attach them to the module (MSVC C5244, Clang -Winclude-angled-in-module-purview)
#ifndef _MSTD_MODULE_PURVIEW
#include <mstd/config.hpp>

#include <mstd/mat.hpp>
#include <mstd/vec_specializations.hpp>
#endif

/// @addtogroup mstd_arithmetic_mat
/// @{

/// @brief Number of columns of a matrix, for structured bindings (auto [c0, c1, c2] = m;).
template<size_t C, size_t R, class T>
struct std::tuple_size<mstd::mat<C, R, T>> : std::integral_constant<size_t, C> {};

/// @brief Type of column I of a matrix, for structured bindings.
template<size_t I, size_t C, size_t R, class T>
struct std::tuple_element<I, mstd::mat<C, R, T>> {
	static_assert(I < C, _MSTD_STATIC_ASSERT_MESSAGE("column index out of range", mstd::utils::static_message("column index ")
																					.append(I)
																					.append(" out of range of a matrix of ")
																					.append(C)
																					.append(" columns")));
	/// @brief Type of the column.
	using type = mstd::vec<R, T>;
};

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
#endif
