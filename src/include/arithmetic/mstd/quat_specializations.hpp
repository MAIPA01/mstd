/*
 * mstd - Maipa's Standard Library
 *
 * Licensed under the BSD 3-Clause License with Attribution Requirement.
 * See the LICENSE file for details: https://github.com/MAIPA01/mstd/blob/main/LICENSE
 *
 * Copyright (c) 2025, Patryk Antosik (MAIPA01)
 */

// std::hash and fmt::formatter of quat are in a separate header, so modules can define them in their purview
#pragma once
#ifndef _MSTD_QUAT_SPECIALIZATIONS_HPP_
	#define _MSTD_QUAT_SPECIALIZATIONS_HPP_

	// in a module purview (see the .mpp files) the headers are already included in the global module fragment, an
	// #include there would attach them to the module (MSVC C5244, Clang -Winclude-angled-in-module-purview)
	#ifndef _MSTD_MODULE_PURVIEW
		#include <mstd/config.hpp>

		#include <mstd/quat.hpp>
		#include <mstd/vec_specializations.hpp>
	#endif

/// @addtogroup mstd_arithmetic_quat
/// @{

/// @brief Hash of a quaternion (combined hashes of scalar and vector part).
template<class T>
struct std::hash<mstd::quat<T>> {
	/// @brief Hash of the quaternion.
	size_t operator()(const mstd::quat<T>& quaternion) const {
		size_t seed = 0;
		mstd::hash_append(seed, quaternion.s, quaternion.v);
		return seed;
	}
};

namespace fmt {
	/// @brief Formats a quaternion as (s, [x, y, z]), the format specification is applied to every value.
	template<class T, class Char>
	struct formatter<mstd::quat<T>, Char> : formatter<mstd::vec<3, T>, Char> {
		/// @brief Writes the quaternion.
		template<class FormatContext>
		auto format(const mstd::quat<T>& quaternion, FormatContext& ctx) const -> decltype(ctx.out()) {
			using value_base = formatter<mstd::utils::format_value_t<T>, Char>;
			auto out		 = ctx.out();
			*out++			 = '(';
			ctx.advance_to(out);
			out	   = value_base::format(static_cast<mstd::utils::format_value_t<T>>(quaternion.s), ctx);
			*out++ = ',';
			*out++ = ' ';
			ctx.advance_to(out);
			out	   = formatter<mstd::vec<3, T>, Char>::format(quaternion.v, ctx);
			*out++ = ')';
			return out;
		}
	};
} // namespace fmt

/// @}
#endif
