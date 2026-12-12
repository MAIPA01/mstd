/*
 * mstd - Maipa's Standard Library
 *
 * Licensed under the BSD 3-Clause License with Attribution Requirement.
 * See the LICENSE file for details: https://github.com/MAIPA01/mstd/blob/main/LICENSE
 *
 * Copyright (c) 2025, Patryk Antosik (MAIPA01)
 */

#pragma once
#ifndef _MSTD_STRCONCAT_HPP_
	#define _MSTD_STRCONCAT_HPP_

	#include <mstd/config.hpp>

	#include <mstd/string_types.hpp>

/**
 * @defgroup mstd_string_strconcat strconcat
 * @ingroup mstd_string
 * @brief String concatenation with one allocation (<mstd/strconcat.hpp>).
 * @{
 */
namespace mstd {
	/// @brief Appends all strings to out, reserving memory once.
	template<class... Strings>
	std::string& concat_to(std::string& out, Strings&&... strs) {
		out.reserve(out.size() + (utils::string_size(strs) + ...));
		(out += ... += strs);
		return out;
	}

	/// @brief Concatenation of all strings (characters, C strings, std::string, std::string_view).
	template<class... Strings>
	std::string concat(Strings&&... strs) {
		std::string str;
		return concat_to(str, std::forward<Strings>(strs)...);
	}
} // namespace mstd

/// @}

#endif