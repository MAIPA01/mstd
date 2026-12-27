/*
 * mstd - Maipa's Standard Library
 *
 * Licensed under the BSD 3-Clause License with Attribution Requirement.
 * See the LICENSE file for details: https://github.com/MAIPA01/mstd/blob/main/LICENSE
 *
 * Copyright (c) 2025, Patryk Antosik (MAIPA01)
 */

// std::hash and fmt::formatter of flags are in a separate header, so modules can define them in their purview
#pragma once
#ifndef _MSTD_FLAGS_SPECIALIZATIONS_HPP_
#define _MSTD_FLAGS_SPECIALIZATIONS_HPP_

// in a module purview (see the .mpp files) the headers are already included in the global module fragment, an
// #include there would attach them to the module (MSVC C5244, Clang -Winclude-angled-in-module-purview)
#ifndef _MSTD_MODULE_PURVIEW
#include <mstd/config.hpp>

#include <mstd/flags.hpp>

#include <fmt/format.h>

#include <functional>
#include <string_view>
#endif

/// @addtogroup mstd_management_flags
/// @{

/// @brief Hash of a set of flags (the same as of its value).
template<class BitsEnum>
struct std::hash<mstd::flags<BitsEnum>> {
	/// @brief Hash of the set.
	size_t operator()(const mstd::flags<BitsEnum> value) const noexcept {
		return std::hash<typename mstd::flags<BitsEnum>::value_type>()(value.value());
	}
};

namespace fmt {
	/// @brief Formats a set of flags as mstd::to_string does ("Read | Write"), the format specification is the one of a
	/// string (e.g. {:>20}).
	template<class BitsEnum>
	struct formatter<mstd::flags<BitsEnum>> : formatter<std::string_view> {
		/// @brief Writes the set.
		template<class FormatContext>
		auto format(const mstd::flags<BitsEnum>& value, FormatContext& ctx) const -> decltype(ctx.out()) {
			return formatter<std::string_view>::format(mstd::to_string(value), ctx);
		}
	};
} // namespace fmt

/// @}
#endif
