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

		/// @brief Decimal number: mantissa * 10^exponent.
		struct decimal {
			/// @brief First digits (up to 19, without zeros at the beginning).
			uint64_t mantissa = 0;
			/// @brief Power of 10.
			int64_t exponent  = 0;
			/// @brief True if the number had more digits.
			bool cut		  = false;

			/// @brief Adds the next digit.
			constexpr void append(const unsigned digit, const bool after_point) noexcept {
				constexpr uint64_t max_mantissa = 1'000'000'000'000'000'000u;
					if (mantissa < max_mantissa) {
						mantissa = (mantissa * 10u) + digit;
						exponent -= after_point ? 1 : 0;
						return;
					}
				cut = cut || digit != 0u;
				exponent += after_point ? 0 : 1;
			}
		};

		/// @brief Value of the decimal number (infinity if it is too big), exact if the mantissa and the power are exact in N,
		/// otherwise the last bits can be wrong.
		template<class N>
		_MSTD_CONSTEXPR20 N decimal_value(const decimal& number) noexcept {
			using limits	= std::numeric_limits<N>;
			N power			= 1;
			N value			= static_cast<N>(number.mantissa);
			bool is_divided = number.exponent < 0;
				if (number.mantissa == 0) { return N(0); }
				for (int64_t left = is_divided ? -number.exponent : number.exponent; left != 0; --left) {
						// the power would be infinite
						if (power > limits::max() / N(10)) {
								// checked first: a multiplication which overflows is not a constant expression
								if (!is_divided && value > limits::max() / power) { return limits::infinity(); }
							value = is_divided ? value / power : value * power;
							power = 1;
								if (value == N(0)) { return value; }
						}
					power *= N(10);
				}
				if (!is_divided && value > limits::max() / power) { return limits::infinity(); }
			return is_divided ? value / power : value * power;
		}

		/// @brief True if decimal_value() is correctly rounded: one rounding of exact numbers (10^e is exact if 5^e is).
		template<class N>
		[[nodiscard]] constexpr bool is_exact_decimal(const decimal& number) noexcept {
			constexpr int digits		   = std::numeric_limits<N>::digits;
			constexpr int64_t max_exponent = digits * 43 / 100; // digits * log5(2)
				if (number.cut || number.exponent > max_exponent || number.exponent < -max_exponent) { return false; }
				if constexpr (digits >= 64) { return true; }
				else { return number.mantissa <= (uint64_t { 1 } << static_cast<unsigned>(digits)); }
		}
	} // namespace utils

/**
 * @brief Parses a hexadecimal number "0x...".
 * @param hex_str parsed string
 * @param num result, changed only on success
 * @return true if the whole string is a valid number which fits into N
 */
#if _MSTD_HAS_CXX20
	template<integral N>
#else
	template<class N, std::enable_if_t<std::is_integral_v<N>, bool> = true>
#endif
	_MSTD_CONSTEXPR20 bool strxtonum(const std::string_view hex_str, N& num) noexcept {
		return utils::parse_prefixed(hex_str, 'x', 16u, num);
	}

/**
 * @brief Parses an octal number "0c...".
 * @param oct_str parsed string
 * @param num result, changed only on success
 * @return true if the whole string is a valid number which fits into N
 */
#if _MSTD_HAS_CXX20
	template<integral N>
#else
	template<class N, std::enable_if_t<std::is_integral_v<N>, bool> = true>
#endif
	_MSTD_CONSTEXPR20 bool strctonum(const std::string_view oct_str, N& num) noexcept {
		return utils::parse_prefixed(oct_str, 'c', 8u, num);
	}

/**
 * @brief Parses a binary number "0b...".
 * @param bin_str parsed string
 * @param num result, changed only on success
 * @return true if the whole string is a valid number which fits into N
 */
#if _MSTD_HAS_CXX20
	template<integral N>
#else
	template<class N, std::enable_if_t<std::is_integral_v<N>, bool> = true>
#endif
	_MSTD_CONSTEXPR20 bool strbtonum(const std::string_view bin_str, N& num) noexcept {
		return utils::parse_prefixed(bin_str, 'b', 2u, num);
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
 *
 * The result is correctly rounded (like std::from_chars) if the number has up to 15 digits (6 for float) or the standard
 * library has std::from_chars of floating points, otherwise (also in constant evaluation) the last bits can be wrong.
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

		[[maybe_unused]] const size_t start = i;
		utils::decimal number;
			for (; i != str.size() && utils::digit_value(str[i]) < 10u; ++i) { number.append(utils::digit_value(str[i]), false); }
			if (i != str.size()) {
					if (str[i] != '.' || i + 1 == str.size()) { return false; }
					for (++i; i != str.size(); ++i) {
							if (utils::digit_value(str[i]) >= 10u) { return false; }
						number.append(utils::digit_value(str[i]), true);
					}
			}

		N res = utils::decimal_value<N>(number);
#if _MSTD_HAS_FLOAT_FROM_CHARS
#if _MSTD_HAS_CXX20
			if (!std::is_constant_evaluated() && !utils::is_exact_decimal<N>(number)) {
#else
			if (!utils::is_exact_decimal<N>(number)) {
#endif
				N rounded = 0;
				const std::from_chars_result result =
				  std::from_chars(str.data() + start, str.data() + str.size(), rounded, std::chars_format::fixed);
					if (result.ec == std::errc()) { res = rounded; }
					// too big, or too close to 0 (then res is good enough)
					else if (result.ec == std::errc::result_out_of_range && res > N(1)) { return false; }
			}
#endif
			if (res > std::numeric_limits<N>::max()) { return false; }
		num = negative ? -res : res;
		return true;
	}
} // namespace mstd

/// @}
#endif
