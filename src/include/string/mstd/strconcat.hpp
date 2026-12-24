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
	namespace utils {
		/// @brief Appends the string to out, nullptr is an empty string.
		template<class String>
		void append_string(std::string& out, const String& str) {
				if constexpr (std::is_pointer_v<String>) {
						if (str == nullptr) { return; }
				}
				// also signed and unsigned characters
				if constexpr (std::is_pointer_v<String> || std::is_array_v<String>) {
					out += reinterpret_cast<const char*>(&str[0]);
				}
				else { out += str; }
		}
	} // namespace utils

	/// @brief Appends all strings to out, reserving memory once (the strings must not be views of out).
	template<class... Strings>
	std::string& concat_to(std::string& out, Strings&&... strs) {
		const size_t size = out.size() + (utils::string_size(strs) + ...);
			// the capacity at least doubles, so appending in a loop is amortized O(1)
			if (size > out.capacity()) { out.reserve(std::max(size, 2 * out.capacity())); }
		(utils::append_string(out, strs), ...);
		return out;
	}

	/// @brief Concatenation of all strings (characters, C strings, std::string, std::string_view), nullptr is an empty string.
	template<class... Strings>
	std::string concat(Strings&&... strs) {
		std::string str;
		return concat_to(str, std::forward<Strings>(strs)...);
	}
} // namespace mstd

/// @}

#endif
