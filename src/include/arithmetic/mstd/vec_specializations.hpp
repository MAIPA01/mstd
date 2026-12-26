/*
 * mstd - Maipa's Standard Library
 *
 * Licensed under the BSD 3-Clause License with Attribution Requirement.
 * See the LICENSE file for details: https://github.com/MAIPA01/mstd/blob/main/LICENSE
 *
 * Copyright (c) 2025, Patryk Antosik (MAIPA01)
 */

// std::hash and fmt::formatter of vec are in a separate header, so modules can define them in their purview
#pragma once
#ifndef _MSTD_VEC_SPECIALIZATIONS_HPP_
#define _MSTD_VEC_SPECIALIZATIONS_HPP_

// in a module purview (see the .mpp files) the headers are already included in the global module fragment, an
// #include there would attach them to the module (MSVC C5244, Clang -Winclude-angled-in-module-purview)
#ifndef _MSTD_MODULE_PURVIEW
#include <mstd/config.hpp>

#include <mstd/vec.hpp>
#endif

/// @addtogroup mstd_arithmetic_vec
/// @{

/// @brief Number of components of a vector, for structured bindings (auto [x, y, z] = v;).
template<size_t N, class T>
struct std::tuple_size<mstd::vec<N, T>> : std::integral_constant<size_t, N> {};

/// @brief Type of component I of a vector, for structured bindings.
template<size_t I, size_t N, class T>
struct std::tuple_element<I, mstd::vec<N, T>> {
	static_assert(I < N,
	  _MSTD_STATIC_ASSERT_MESSAGE("component index out of range", mstd::utils::static_message("component index ")
																	.append(I)
																	.append(" out of range of a vector of ")
																	.append(N)
																	.append(" components")));
	/// @brief Type of the component.
	using type = T;
};

/// @brief Hash of a vector (combined hashes of components).
template<size_t N, class T>
struct std::hash<mstd::vec<N, T>> {
	/// @brief Hash of the vector.
	size_t operator()(const mstd::vec<N, T>& vector) const {
		size_t seed = 0;
		mstd::hash_range(seed, vector.data(), vector.data() + N);
		return seed;
	}
};

/// @brief {fmt} library, mstd adds formatters of its types.
namespace fmt {
	/// @brief Formats a vector as [x, y, ...], the format specification is applied to every component.
	template<size_t N, class T, class Char>
	struct formatter<mstd::vec<N, T>, Char> : formatter<mstd::utils::format_value_t<T>, Char> {
		/// @brief Writes the vector.
		template<class FormatContext>
		auto format(const mstd::vec<N, T>& vector, FormatContext& ctx) const -> decltype(ctx.out()) {
			using base = formatter<mstd::utils::format_value_t<T>, Char>;
			auto out   = ctx.out();
			*out++	   = '[';
				for (size_t i = 0; i != N; ++i) {
						if (i != 0) {
							*out++ = ',';
							*out++ = ' ';
						}
					ctx.advance_to(out);
					out = base::format(static_cast<mstd::utils::format_value_t<T>>(vector[i]), ctx);
				}
			*out++ = ']';
			return out;
		}
	};
} // namespace fmt

/// @}
#endif
