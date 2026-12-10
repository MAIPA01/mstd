/*
 * mstd - Maipa's Standard Library
 *
 * Licensed under the BSD 3-Clause License with Attribution Requirement.
 * See the LICENSE file for details: https://github.com/MAIPA01/mstd/blob/main/LICENSE
 *
 * Copyright (c) 2025, Patryk Antosik (MAIPA01)
 */

#pragma once
#ifndef _MSTD_STRTONUM_HPP_
	#define _MSTD_STRTONUM_HPP_

	#include <mstd/config.hpp>

	#include <mstd/overflow_operations.hpp>
	#include <mstd/string_types.hpp>

/**
 * @defgroup mstd_string_strtonum strtonum
 * @ingroup mstd_string
 * @brief Parsing numbers without exceptions (<mstd/strtonum.hpp>).
 * @{
 */
namespace mstd {
	namespace utils {
		/// @brief Value of a digit in bases up to 36 (36 if c is not a digit).
		constexpr unsigned digit_value(const char c) noexcept {
				if (c >= '0' && c <= '9') { return static_cast<unsigned>(c - '0'); }
				if (c >= 'a' && c <= 'z') { return static_cast<unsigned>(c - 'a') + 10u; }
				if (c >= 'A' && c <= 'Z') { return static_cast<unsigned>(c - 'A') + 10u; }
			return 36u;
		}

		/// @brief Parses digits of str from index i in the base, num is changed only on success.
		template<class N>
		_MSTD_CONSTEXPR20 bool parse_number(const std::string_view str, size_t i, const unsigned base, const bool negative,
		  N& num) noexcept {
				if (i == str.size()) { return false; }
			N res = 0;
				for (; i != str.size(); ++i) {
					const unsigned digit = digit_value(str[i]);
						if (digit >= base || mul_overflow(res, base, res) ||
							(negative ? sub_overflow(res, digit, res) : add_overflow(res, digit, res))) {
							return false;
						}
				}
			num = res;
			return true;
		}

		/// @brief Parses "0<prefix><digits>" in the base.
		template<class N>
		_MSTD_CONSTEXPR20 bool parse_prefixed(const std::string_view str, const char prefix, const unsigned base,
		  N& num) noexcept {
			return str.size() > 2 && str[0] == '0' && str[1] == prefix && parse_number(str, 2, base, false, num);
		}

		/// @brief Parses ("+"|"-")* digits or a prefixed (0x, 0c, 0b) number.
		template<class N>
		_MSTD_CONSTEXPR20 bool parse_integer(const std::string_view str, N& num) noexcept {
				if (str.size() > 2 && str[0] == '0') {
						if (str[1] == 'b') { return parse_prefixed(str, 'b', 2u, num); }
						if (str[1] == 'c') { return parse_prefixed(str, 'c', 8u, num); }
						if (str[1] == 'x') { return parse_prefixed(str, 'x', 16u, num); }
				}
			size_t i	  = 0;
			bool negative = false;
				for (; i != str.size() && (str[i] == '+' || (std::is_signed_v<N> && str[i] == '-')); ++i) {
					negative = negative != (str[i] == '-');
				}
			return parse_number(str, i, 10u, negative, num);
		}
	} // namespace utils

	/**
	 * @brief Parses a hexadecimal number "0x...".
	 * @param hexStr parsed string
	 * @param num result, changed only on success
	 * @return true if the whole string is a valid number which fits into N
	 */
	#if _MSTD_HAS_CXX20
	template<integral N>
	#else
	template<class N, std::enable_if_t<std::is_integral_v<N>, bool> = true>
	#endif
	_MSTD_CONSTEXPR20 bool strxtonum(const std::string_view hexStr, N& num) noexcept {
		return utils::parse_prefixed(hexStr, 'x', 16u, num);
	}

	/**
	 * @brief Parses an octal number "0c...".
	 * @param octStr parsed string
	 * @param num result, changed only on success
	 * @return true if the whole string is a valid number which fits into N
	 */
	#if _MSTD_HAS_CXX20
	template<integral N>
	#else
	template<class N, std::enable_if_t<std::is_integral_v<N>, bool> = true>
	#endif
	_MSTD_CONSTEXPR20 bool strctonum(const std::string_view octStr, N& num) noexcept {
		return utils::parse_prefixed(octStr, 'c', 8u, num);
	}

	/**
	 * @brief Parses a binary number "0b...".
	 * @param binStr parsed string
	 * @param num result, changed only on success
	 * @return true if the whole string is a valid number which fits into N
	 */
	#if _MSTD_HAS_CXX20
	template<integral N>
	#else
	template<class N, std::enable_if_t<std::is_integral_v<N>, bool> = true>
	#endif
	_MSTD_CONSTEXPR20 bool strbtonum(const std::string_view binStr, N& num) noexcept {
		return utils::parse_prefixed(binStr, 'b', 2u, num);
	}

	/**
	 * @brief Parses a signed integer: ("+"|"-")* digits, 0x..., 0c... or 0b...
	 * @param str parsed string
	 * @param num result, changed only on success
	 * @return true if the whole string is a valid number which fits into N
	 */
	#if _MSTD_HAS_CXX20
	template<signed_integral N>
	#else
	template<class N, std::enable_if_t<mstd::is_signed_integral_v<N>, bool> = true>
	#endif
	_MSTD_CONSTEXPR20 bool strtonum(const std::string_view str, N& num) noexcept {
		return utils::parse_integer(str, num);
	}

	/**
	 * @brief Parses an unsigned integer: "+"* digits, 0x..., 0c... or 0b...
	 * @param str parsed string
	 * @param num result, changed only on success
	 * @return true if the whole string is a valid number which fits into N
	 */
	#if _MSTD_HAS_CXX20
	template<unsigned_integral N>
	#else
	template<class N, std::enable_if_t<mstd::is_unsigned_integral_v<N>, bool> = true>
	#endif
	_MSTD_CONSTEXPR20 bool strtounum(const std::string_view str, N& num) noexcept {
		return utils::parse_integer(str, num);
	}

	/**
	 * @brief Parses a floating point number: ("+"|"-")* digits[.digits] or .digits.
	 * @param str parsed string
	 * @param num result, changed only on success
	 * @return true if the whole string is a valid number which fits into N
	 */
	#if _MSTD_HAS_CXX20
	template<floating_point N>
	#else
	template<class N, std::enable_if_t<std::is_floating_point_v<N>, bool> = true>
	#endif
	_MSTD_CONSTEXPR20 bool strtofp(const std::string_view str, N& num) noexcept {
		size_t i	  = 0;
		bool negative = false;
			for (; i != str.size() && (str[i] == '+' || str[i] == '-'); ++i) { negative = negative != (str[i] == '-'); }
			if (i == str.size()) { return false; }

		N res = 0;
			for (; i != str.size() && utils::digit_value(str[i]) < 10u; ++i) {
				res = (res * N(10)) + N(utils::digit_value(str[i]));
			}
			if (i != str.size()) {
					if (str[i] != '.' || i + 1 == str.size()) { return false; }
				++i;
				N divisor = 1;
					for (; i != str.size(); ++i) {
							if (utils::digit_value(str[i]) >= 10u) { return false; }
						divisor *= N(10);
						res += N(utils::digit_value(str[i])) / divisor;
					}
			}
		num = negative ? -res : res;
		return true;
	}
} // namespace mstd

/// @}
#endif
