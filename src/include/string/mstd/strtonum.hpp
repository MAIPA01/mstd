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

#include <mstd/expected.hpp>
#include <mstd/overflow_operations.hpp>
#include <mstd/string_types.hpp>

/**
 * @defgroup mstd_string_strtonum strtonum
 * @ingroup mstd_string
 * @brief Parsing numbers without exceptions (<mstd/strtonum.hpp>).
 * @{
 */
namespace mstd {
	/// @brief Why a text is not a number.
	enum class number_error : uint8_t {
		/// @brief There are no digits: an empty text, only signs or only a prefix.
		Empty,
		/// @brief A character which is not allowed there, also a wrong prefix or a minus of an unsigned number.
		InvalidCharacter,
		/// @brief The whole text is a number, but it does not fit into the type.
		OutOfRange
	};

	namespace utils {
		/// @brief Value of a digit in bases up to 36 (36 if c is not a digit).
		constexpr unsigned digit_value(const char c) noexcept {
				if (c >= '0' && c <= '9') { return static_cast<unsigned>(c - '0'); }
				if (c >= 'a' && c <= 'z') { return static_cast<unsigned>(c - 'a') + 10u; }
				if (c >= 'A' && c <= 'Z') { return static_cast<unsigned>(c - 'A') + 10u; }
			return 36u;
		}

		/// @brief Error of digits of str which are wrong or too many from index i: it is out of range only if all of them are digits.
		constexpr number_error digits_error(const std::string_view str, size_t i, const unsigned base) noexcept {
				for (; i != str.size(); ++i) {
						if (digit_value(str[i]) >= base) { return number_error::InvalidCharacter; }
				}
			return number_error::OutOfRange;
		}

		/// @brief Parses digits of str from index i in the base.
		template<class N>
		_MSTD_CONSTEXPR20 expected<N, number_error> parse_number(const std::string_view str, size_t i, const unsigned base,
		  const bool negative) noexcept {
				if (i == str.size()) { return unexpected(number_error::Empty); }
			N res = 0;
				for (; i != str.size(); ++i) {
					const unsigned digit = digit_value(str[i]);
						if (digit >= base || mul_overflow(res, base, res) ||
							(negative ? sub_overflow(res, digit, res) : add_overflow(res, digit, res))) {
							return unexpected(digits_error(str, i, base));
						}
				}
			return res;
		}

		/// @brief Parses "0<prefix><digits>" in the base.
		template<class N>
		_MSTD_CONSTEXPR20 expected<N, number_error> parse_prefixed(const std::string_view str, const char prefix,
		  const unsigned base) noexcept {
				if (str.empty()) { return unexpected(number_error::Empty); }
				if (str.size() < 2 || str[0] != '0' || str[1] != prefix) { return unexpected(number_error::InvalidCharacter); }
			return parse_number<N>(str, 2, base, false);
		}

		/// @brief Parses ("+"|"-")* digits or a prefixed (0x, 0c, 0b) number.
		template<class N>
		_MSTD_CONSTEXPR20 expected<N, number_error> parse_integer(const std::string_view str) noexcept {
				if (str.size() >= 2 && str[0] == '0') {
						if (str[1] == 'b') { return parse_number<N>(str, 2, 2u, false); }
						if (str[1] == 'c') { return parse_number<N>(str, 2, 8u, false); }
						if (str[1] == 'x') { return parse_number<N>(str, 2, 16u, false); }
				}
			size_t i	  = 0;
			bool negative = false;
				for (; i != str.size() && (str[i] == '+' || (std::is_signed_v<N> && str[i] == '-')); ++i) {
					negative = negative != (str[i] == '-');
				}
			return parse_number<N>(str, i, 10u, negative);
		}

		/// @brief Assigns the parsed number to num, returns false (and does not change num) if there is an error.
		template<class N>
		_MSTD_CONSTEXPR20 bool assign_number(const expected<N, number_error>& parsed, N& num) noexcept {
				if (parsed.has_value()) { num = *parsed; }
			return parsed.has_value();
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

		/// @brief Parses ("+"|"-")* digits[.digits] or .digits (see strtofp()).
		template<class N>
		_MSTD_CONSTEXPR20 expected<N, number_error> parse_floating_point(const std::string_view str) noexcept {
			size_t i	  = 0;
			bool negative = false;
				for (; i != str.size() && (str[i] == '+' || str[i] == '-'); ++i) { negative = negative != (str[i] == '-'); }
				if (i == str.size()) { return unexpected(number_error::Empty); }

			[[maybe_unused]] const size_t start = i;
			decimal number;
				for (; i != str.size() && digit_value(str[i]) < 10u; ++i) { number.append(digit_value(str[i]), false); }
				if (i != str.size()) {
						if (str[i] != '.' || i + 1 == str.size()) { return unexpected(number_error::InvalidCharacter); }
						for (++i; i != str.size(); ++i) {
								if (digit_value(str[i]) >= 10u) { return unexpected(number_error::InvalidCharacter); }
							number.append(digit_value(str[i]), true);
						}
				}

			N res = decimal_value<N>(number);
#if _MSTD_HAS_FLOAT_FROM_CHARS
#if _MSTD_HAS_CXX20
				if (!std::is_constant_evaluated() && !is_exact_decimal<N>(number)) {
#else
				if (!is_exact_decimal<N>(number)) {
#endif
					N rounded = 0;
					const std::from_chars_result result =
					  std::from_chars(str.data() + start, str.data() + str.size(), rounded, std::chars_format::fixed);
						if (result.ec == std::errc()) { res = rounded; }
						// too big, or too close to 0 (then res is good enough)
						else if (result.ec == std::errc::result_out_of_range && res > N(1)) {
							return unexpected(number_error::OutOfRange);
						}
				}
#endif
				if (res > std::numeric_limits<N>::max()) { return unexpected(number_error::OutOfRange); }
			return negative ? -res : res;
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
		return utils::assign_number(utils::parse_prefixed<N>(hex_str, 'x', 16u), num);
	}

/**
 * @brief Parses a hexadecimal number "0x...".
 *
 * For example: strxtonum<int>(text). It works like the overload with the second argument.
 * @tparam N type of the number
 * @param hex_str parsed string
 * @return the number or the reason why it is not one
 */
#if _MSTD_HAS_CXX20
	template<integral N>
#else
	template<class N, std::enable_if_t<std::is_integral_v<N>, bool> = true>
#endif
	[[nodiscard]] _MSTD_CONSTEXPR20 expected<N, number_error> strxtonum(const std::string_view hex_str) noexcept {
		// TODO: merge with the overload above in the next major version (leave only this one)
		return utils::parse_prefixed<N>(hex_str, 'x', 16u);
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
		return utils::assign_number(utils::parse_prefixed<N>(oct_str, 'c', 8u), num);
	}

/**
 * @brief Parses an octal number "0c...".
 *
 * For example: strctonum<int>(text). It works like the overload with the second argument.
 * @tparam N type of the number
 * @param oct_str parsed string
 * @return the number or the reason why it is not one
 */
#if _MSTD_HAS_CXX20
	template<integral N>
#else
	template<class N, std::enable_if_t<std::is_integral_v<N>, bool> = true>
#endif
	[[nodiscard]] _MSTD_CONSTEXPR20 expected<N, number_error> strctonum(const std::string_view oct_str) noexcept {
		// TODO: merge with the overload above in the next major version (leave only this one)
		return utils::parse_prefixed<N>(oct_str, 'c', 8u);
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
		return utils::assign_number(utils::parse_prefixed<N>(bin_str, 'b', 2u), num);
	}

/**
 * @brief Parses a binary number "0b...".
 *
 * For example: strbtonum<int>(text). It works like the overload with the second argument.
 * @tparam N type of the number
 * @param bin_str parsed string
 * @return the number or the reason why it is not one
 */
#if _MSTD_HAS_CXX20
	template<integral N>
#else
	template<class N, std::enable_if_t<std::is_integral_v<N>, bool> = true>
#endif
	[[nodiscard]] _MSTD_CONSTEXPR20 expected<N, number_error> strbtonum(const std::string_view bin_str) noexcept {
		// TODO: merge with the overload above in the next major version (leave only this one)
		return utils::parse_prefixed<N>(bin_str, 'b', 2u);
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
		return utils::assign_number(utils::parse_integer<N>(str), num);
	}

/**
 * @brief Parses a signed integer: ("+"|"-")* digits, 0x..., 0c... or 0b...
 *
 * For example: strtonum<int>(text). It works like the overload with the second argument.
 * @tparam N type of the number
 * @param str parsed string
 * @return the number or the reason why it is not one
 */
#if _MSTD_HAS_CXX20
	template<signed_integral N>
#else
	template<class N, std::enable_if_t<mstd::is_signed_integral_v<N>, bool> = true>
#endif
	[[nodiscard]] _MSTD_CONSTEXPR20 expected<N, number_error> strtonum(const std::string_view str) noexcept {
		// TODO: merge with the overload above in the next major version (leave only this one)
		return utils::parse_integer<N>(str);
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
		return utils::assign_number(utils::parse_integer<N>(str), num);
	}

/**
 * @brief Parses an unsigned integer: "+"* digits, 0x..., 0c... or 0b...
 *
 * For example: strtounum<unsigned>(text). It works like the overload with the second argument.
 * @tparam N type of the number
 * @param str parsed string
 * @return the number or the reason why it is not one
 */
#if _MSTD_HAS_CXX20
	template<unsigned_integral N>
#else
	template<class N, std::enable_if_t<mstd::is_unsigned_integral_v<N>, bool> = true>
#endif
	[[nodiscard]] _MSTD_CONSTEXPR20 expected<N, number_error> strtounum(const std::string_view str) noexcept {
		// TODO: merge with the overload above in the next major version (leave only this one)
		return utils::parse_integer<N>(str);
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
		return utils::assign_number(utils::parse_floating_point<N>(str), num);
	}

/**
 * @brief Parses a floating point number: ("+"|"-")* digits[.digits] or .digits.
 *
 * For example: strtofp<float>(text). It works like the overload with the second argument.
 * @tparam N type of the number
 * @param str parsed string
 * @return the number or the reason why it is not one
 */
#if _MSTD_HAS_CXX20
	template<floating_point N>
#else
	template<class N, std::enable_if_t<std::is_floating_point_v<N>, bool> = true>
#endif
	[[nodiscard]] _MSTD_CONSTEXPR20 expected<N, number_error> strtofp(const std::string_view str) noexcept {
		// TODO: merge with the overload above in the next major version (leave only this one)
		return utils::parse_floating_point<N>(str);
	}
} // namespace mstd

/// @}
#endif
