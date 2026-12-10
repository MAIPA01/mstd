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
		const auto isNotSpace = [](const unsigned char ch) { return std::isspace(ch) == 0; };
		const auto start	  = std::find_if(str.begin(), str.end(), isNotSpace);
		const auto end		  = std::find_if(str.rbegin(), str.rend(), isNotSpace).base();
		return start < end ? std::string(start, end) : std::string();
	}
} // namespace mstd

/// @}

#endif