/*
 * mstd - Maipa's Standard Library
 *
 * Licensed under the BSD 3-Clause License with Attribution Requirement.
 * See the LICENSE file for details: https://github.com/MAIPA01/mstd/blob/main/LICENSE
 *
 * Copyright (c) 2025, Patryk Antosik (MAIPA01)
 */

#pragma once
#ifndef _MSTD_ISSTRNUM_HPP_
	#define _MSTD_ISSTRNUM_HPP_

	#include <mstd/config.hpp>

	#include <mstd/string_types.hpp>

/**
 * @defgroup mstd_string_isstrnum isstrnum
 * @ingroup mstd_string
 * @brief Checking if strings are numbers (<mstd/isstrnum.hpp>).
 * @{
 */
namespace mstd {
	/// @brief Checks if str is a hexadecimal number "0x...".
	inline bool isstrhex(const std::string_view str) {
			if (str.size() <= 2) { return false; }
			if (str[0] != '0' || str[1] != 'x') { return false; }

			for (size_t i = 2; i != str.size(); ++i) {
					if ((str[i] < '0' || str[i] > '9') && (str[i] < 'a' || str[i] > 'f') && (str[i] < 'A' || str[i] > 'F')) {
						return false;
					}
			}

		return true;
	}

	/// @brief Checks if str is an octal number "0c...".
	inline bool isstroct(const std::string_view str) {
			if (str.size() <= 2) { return false; }
			if (str[0] != '0' || str[1] != 'c') { return false; }

			for (size_t i = 2; i != str.size(); ++i) {
					if (str[i] < '0' || str[i] > '7') { return false; }
			}

		return true;
	}

	/// @brief Checks if str is a binary number "0b...".
	inline bool isstrbin(const std::string_view str) {
			if (str.size() <= 2) { return false; }
			if (str[0] != '0' || str[1] != 'b') { return false; }

			for (size_t i = 2; i != str.size(); ++i) {
					if (str[i] < '0' || str[i] > '1') { return false; }
			}

		return true;
	}

	/// @brief Checks if str is a signed integer (see strtonum()).
	inline bool isstrnum(const std::string_view str) {
			if (str.empty()) { return false; }

			if (str.size() > 2 && str[0] == '0') {
					if (str[1] == 'b') { return isstrbin(str); }

					if (str[1] == 'c') { return isstroct(str); }

					if (str[1] == 'x') { return isstrhex(str); }
			}

		size_t i = 0;
			while (str[i] == '+' || str[i] == '-') {
				++i;
					if (i == str.size()) { return false; }
			}

			for (; i != str.size(); ++i) {
					if (str[i] < '0' || str[i] > '9') { return false; }
			}

		return true;
	}

	/// @brief Checks if str is an unsigned integer (see strtounum()).
	inline bool isstrunum(const std::string_view str) {
			if (str.empty()) { return false; }

			if (str.size() > 2 && str[0] == '0') {
					if (str[1] == 'b') { return isstrbin(str); }

					if (str[1] == 'c') { return isstroct(str); }

					if (str[1] == 'x') { return isstrhex(str); }
			}

		size_t i = 0;
			while (str[i] == '+') {
				++i;
					if (i == str.size()) { return false; }
			}

			for (; i != str.size(); ++i) {
					if (str[i] < '0' || str[i] > '9') { return false; }
			}

		return true;
	}

	/// @brief Checks if str is a floating point number (see strtofp()).
	inline bool isstrfp(const std::string_view str) {
			if (str.empty()) { return false; }

		size_t i = 0;
			while (str[i] == '+' || str[i] == '-') {
				++i;
					if (i == str.size()) { return false; }
			}

			while (str[i] >= '0' && str[i] <= '9') {
				++i;
					if (i == str.size()) { return true; }
			}

			if (str[i] == '.') {
				++i;
					if (i == str.size()) { return false; }

					while (str[i] >= '0' && str[i] <= '9') {
						++i;
							if (i == str.size()) { return true; }
					}
			}

		return false;
	}
} // namespace mstd

/// @}

#endif