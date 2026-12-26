/*
 * mstd - Maipa's Standard Library
 *
 * Licensed under the BSD 3-Clause License with Attribution Requirement.
 * See the LICENSE file for details: https://github.com/MAIPA01/mstd/blob/main/LICENSE
 *
 * Copyright (c) 2025, Patryk Antosik (MAIPA01)
 */

#pragma once
#ifndef _MSTD_STRMODS_HPP_
#define _MSTD_STRMODS_HPP_

#include <mstd/config.hpp>

#include <mstd/string_types.hpp>

/**
 * @defgroup mstd_string_strmods strmods
 * @ingroup mstd_string
 * @brief String modifications (<mstd/strmods.hpp>).
 * @{
 */
namespace mstd {
	/// @brief Copy of str without leading and trailing whitespace.
	inline std::string trim(const std::string_view str) {
		// loops instead of std::find_if: GCC 14 fails on it in modules (internal compiler error, lost [[fallthrough]])
		const auto is_space = [](const char ch) { return std::isspace(static_cast<unsigned char>(ch)) != 0; };
		size_t start = 0, end = str.size();
			while (start != end && is_space(str[start])) { ++start; }
			while (end != start && is_space(str[end - 1])) { --end; }
		return std::string(str.substr(start, end - start));
	}
} // namespace mstd

/// @}

#endif
