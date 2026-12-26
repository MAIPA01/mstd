/*
 * mstd - Maipa's Standard Library
 *
 * Licensed under the BSD 3-Clause License with Attribution Requirement.
 * See the LICENSE file for details: https://github.com/MAIPA01/mstd/blob/main/LICENSE
 *
 * Copyright (c) 2025, Patryk Antosik (MAIPA01)
 */

#pragma once
#ifndef _MSTD_STATIC_MESSAGE_HPP_
#define _MSTD_STATIC_MESSAGE_HPP_

#include <mstd/config.hpp>

#include <cstddef>
#include <string_view>

/// @addtogroup mstd_main
/// @{
namespace mstd::utils {
	/**
	 * @brief Text built at compile time for messages of static_assert (C++26: static_assert(condition, message) with
	 * message.size() and message.data()), e.g. static_message("index ").append(I).append(" out of range").
	 * @details At most 255 characters, longer text is cut.
	 */
	class static_message {
		/// @brief Characters.
		char _text[255] {};
		/// @brief Number of characters.
		size_t _size = 0;

	public:
		/// @brief Empty text.
		constexpr static_message() noexcept = default;

		/// @brief The given text.
		explicit constexpr static_message(const std::string_view text) noexcept { *this = append(text); }

		/// @brief Copy of the text with text appended.
		[[nodiscard]] constexpr static_message append(const std::string_view text) const noexcept {
			static_message result = *this;
				for (const char character : text) {
						if (result._size != sizeof(result._text)) { result._text[result._size++] = character; }
				}
			return result;
		}

		/// @brief Copy of the text with the character appended.
		[[nodiscard]] constexpr static_message append(const char character) const noexcept {
			return append(std::string_view(&character, 1));
		}

		/// @brief Copy of the text with the decimal number appended.
		[[nodiscard]] constexpr static_message append(size_t number) const noexcept {
			char digits[20] {};
			size_t count = 0;
				do {
					digits[count++] = static_cast<char>('0' + (number % 10));
					number /= 10;
			} while (number != 0);
			static_message result = *this;
				while (count != 0) { result = result.append(digits[--count]); }
			return result;
		}

		/// @brief Number of characters.
		[[nodiscard]] constexpr size_t size() const noexcept { return _size; }

		/// @brief The characters (not null-terminated).
		[[nodiscard]] constexpr const char* data() const noexcept { return _text; }
	};
} // namespace mstd::utils

/// @}

#endif
