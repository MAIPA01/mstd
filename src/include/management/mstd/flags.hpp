/*
 * mstd - Maipa's Standard Library
 *
 * Licensed under the BSD 3-Clause License with Attribution Requirement.
 * See the LICENSE file for details: https://github.com/MAIPA01/mstd/blob/main/LICENSE
 *
 * Copyright (c) 2025, Patryk Antosik (MAIPA01)
 */

#pragma once
#ifndef _MSTD_FLAGS_HPP_
#define _MSTD_FLAGS_HPP_

#include <mstd/config.hpp>

#include <mstd/enums.hpp>
#include <mstd/management_types.hpp>

#include <ostream>
#include <string>

/**
 * @defgroup mstd_management_flags flags
 * @ingroup mstd_management
 * @brief Type-safe set of enum bit flags (<mstd/flags.hpp>).
 * @{
 */
namespace mstd {
#if _MSTD_HAS_CXX20
	template<class BitsEnum>
#else
	template<class BitsEnum, std::enable_if_t<std::is_enum_v<BitsEnum>, bool>>
#endif
	_MSTD_REQUIRES(std::is_enum_v<BitsEnum>)
	/**
	 * @brief Set of bit flags of an enum.
	 * @tparam BitsEnum enum whose values are single bits
	 */
	class flags {
	public:
		/// @brief Enum of bits.
		using bits_type	 = BitsEnum;
		/// @brief Underlying integer of the enum.
		using value_type = std::underlying_type_t<BitsEnum>;

	private:
		/// @brief Unsigned integer of the bits (bitwise operators on unsigned values).
		using _unsigned_type = utils::enum_bits_t<BitsEnum>;

		/// @brief Result of a conversion which is not used: for bool there is already operator bool.
		struct _not_used {
			/// @brief Nothing.
			constexpr _not_used(const bool) noexcept {}
		};

		/// @brief Bits.
		value_type _flags = 0;

	public:
#pragma region DEFAULT_CONSTRUCTORS
		/// @brief Empty set.
		constexpr flags() noexcept					 = default;
		/// @brief Copy and move constructors.
		/// @{
		constexpr flags(const flags& other) noexcept = default;
		constexpr flags(flags&& other) noexcept		 = default;
		/// @}
#pragma endregion

#pragma region CONVERSIONS_CONSTRUCTORS

		/// @brief Set with one bit.
		constexpr flags(const bits_type bit) noexcept : _flags(static_cast<value_type>(bit)) {}

		/// @brief Set from raw bits.
		explicit constexpr flags(const value_type bits) noexcept : _flags(bits) {}

#pragma endregion

		_MSTD_CONSTEXPR20 ~flags() noexcept = default;

#pragma region DEFAULT_ASSIGNMENT_OPERATOR
		/// @brief Copy and move assignment.
		/// @{
		constexpr flags& operator=(const flags& other) noexcept = default;
		constexpr flags& operator=(flags&& other) noexcept		= default;
		/// @}
#pragma endregion

		/// @brief Checks if all bits of other are set.
		[[nodiscard]] constexpr bool contains(const flags other) const noexcept { return (*this & other) == other; }

		/// @brief Raw bits.
		[[nodiscard]] constexpr value_type value() const noexcept { return _flags; }

		/// @brief Raw bits.
		[[nodiscard]] constexpr explicit
		  operator std::conditional_t<std::is_same_v<value_type, bool>, _not_used, value_type>() const noexcept {
			return value();
		}

		/// @brief Union of sets (also with a bit on either side).
		[[nodiscard]] friend constexpr flags operator|(const flags set, const flags other) noexcept {
			return flags(static_cast<value_type>(static_cast<_unsigned_type>(set._flags) |
												 static_cast<_unsigned_type>(other._flags)));
		}

		/// @brief Intersection of sets (also with a bit on either side).
		[[nodiscard]] friend constexpr flags operator&(const flags set, const flags other) noexcept {
			return flags(static_cast<value_type>(static_cast<_unsigned_type>(set._flags) &
												 static_cast<_unsigned_type>(other._flags)));
		}

		/// @brief Symmetric difference of sets (also with a bit on either side).
		[[nodiscard]] friend constexpr flags operator^(const flags set, const flags other) noexcept {
			return flags(static_cast<value_type>(static_cast<_unsigned_type>(set._flags) ^
												 static_cast<_unsigned_type>(other._flags)));
		}

		/// @brief Adds bits of other.
		constexpr flags& operator|=(const flags other) noexcept {
			_flags = static_cast<value_type>(static_cast<_unsigned_type>(_flags) | static_cast<_unsigned_type>(other._flags));
			return *this;
		}

		/// @brief Keeps only bits also set in other.
		constexpr flags& operator&=(const flags other) noexcept {
			_flags = static_cast<value_type>(static_cast<_unsigned_type>(_flags) & static_cast<_unsigned_type>(other._flags));
			return *this;
		}

		/// @brief Toggles bits of other.
		constexpr flags& operator^=(const flags other) noexcept {
			_flags = static_cast<value_type>(static_cast<_unsigned_type>(_flags) ^ static_cast<_unsigned_type>(other._flags));
			return *this;
		}

		/// @brief Checks if sets are equal.
		[[nodiscard]] constexpr bool operator==(const flags other) const noexcept { return _flags == other._flags; }

		/// @brief Negation of operator==.
		[[nodiscard]] constexpr bool operator!=(const flags other) const noexcept { return !(*this == other); }

		/// @brief Complement of the set: every other bit of the underlying type, also bits without a name (~set & E::All has
		/// only the named ones).
		[[nodiscard]] constexpr flags operator~() const noexcept {
				// ~ of a bool is an int which is never 0
				if constexpr (std::is_same_v<value_type, bool>) { return flags(!_flags); }
				else { return flags(static_cast<value_type>(static_cast<_unsigned_type>(~static_cast<_unsigned_type>(_flags)))); }
		}

		/// @brief True if no bit is set.
		[[nodiscard]] constexpr bool operator!() const noexcept { return _flags == 0; }

		/// @brief True if any bit is set (explicit: a set is not converted to 0/1 in integer expressions).
		[[nodiscard]] constexpr explicit operator bool() const noexcept { return _flags != 0; }
	};

	namespace utils {
		/// @brief The most bits with one name which are in bits and contain the lowest of them (only this bit if there is no
		/// such name): all the bits or one of mstd::enum_values.
		template<class E>
		[[nodiscard]] constexpr enum_bits_t<E> named_bits(const enum_bits_t<E> bits) {
				if constexpr (enum_has_names_v<E>) {
						// NOLINTNEXTLINE(clang-analyzer-optin.core.EnumCastOutOfRange): a set can be a value without a name
						if (enum_has_name(static_cast<E>(bits))) { return bits; }
				}

			enum_bits_t<E> result = lowest_bit(bits);
				if constexpr (enum_known_v<decltype(enum_values<E>)>) {
						for (const E value : enum_values<E>) {
							const auto candidate = static_cast<enum_bits_t<E>>(value);
							const bool is_part	 = (candidate & lowest_bit(bits)) != 0 && (candidate | bits) == bits;
								if (is_part && bits_count(candidate) > bits_count(result)) { result = candidate; }
						}
				}
			return result;
		}

		/// @brief Adds the name of the bits, or their hexadecimal value (0x40) if they have no name.
		template<class E>
		void append_bits(std::string& text, enum_bits_t<E> bits) {
				if constexpr (enum_has_names_v<E>) {
					// a reference keeps a returned std::string alive
					// NOLINTNEXTLINE(clang-analyzer-optin.core.EnumCastOutOfRange): a set can be a value without a name
					const auto& name = enum_name(static_cast<E>(bits));
						if (std::string_view(name) != std::string_view("UNKNOWN")) {
							text += std::string_view(name);
							return;
						}
				}
			text += "0x";
			const auto digits = static_cast<std::ptrdiff_t>(text.size());
				do {
					text.insert(text.begin() + digits, "0123456789abcdef"[bits & 0xFu]);
					bits = static_cast<enum_bits_t<E>>(bits >> 4u);
			} while (bits != 0);
		}
	} // namespace utils

	/**
	 * @brief Names of the set bits joined with " | ", e.g. "Read | Write | 0x40".
	 * @details Bits are named by to_string of the enum (found by argument-dependent lookup), bits without a name
	 * (to_string returns "UNKNOWN" or the enum has no to_string) are written in hexadecimal. A name of many bits is
	 * preferred to the names of its bits: when it is the whole set (or its rest), and also as a part of a set if
	 * mstd::enum_values is known (enums of the ENUM_FLAGS macros): "ReadWrite | Run". An empty set is "None" if
	 * mstd::enum_none is known, "0x0" otherwise, the set of every bit of mstd::enum_all is "All" (to_string of the enum
	 * can give other names of them).
	 */
#if _MSTD_HAS_CXX20
	template<class BitsEnum>
	requires (std::is_enum_v<BitsEnum>)
#else
	template<class BitsEnum, std::enable_if_t<std::is_enum_v<BitsEnum>, bool> = true>
#endif
	[[nodiscard]] std::string to_string(const flags<BitsEnum>& value) {
		using bits_type = utils::enum_bits_t<BitsEnum>;
		// NOLINTNEXTLINE(bugprone-signed-char-misuse): bits_type has the size of the value, there is no sign extension
		auto bits		= static_cast<bits_type>(value.value());
		std::string result;

		// the set equal to enum_none or enum_all: its own name or the default one
		[[maybe_unused]] const auto is_special = [&](const BitsEnum special, const std::string_view name) -> bool {
			if (bits != static_cast<bits_type>(special)) { return false; }
		result = name;
			if constexpr (utils::enum_has_names_v<BitsEnum>) {
					if (utils::enum_has_name(special)) { result = std::string_view(utils::enum_name(special)); }
			}
		return true;
		};
			if constexpr (utils::enum_known_v<decltype(enum_none<BitsEnum>)>) {
					if (is_special(enum_none<BitsEnum>, "None")) { return result; }
			}
			if constexpr (utils::enum_known_v<decltype(enum_all<BitsEnum>)>) {
					if (is_special(enum_all<BitsEnum>, "All")) { return result; }
			}
			if (bits == 0) { return "0x0"; }

			while (bits != 0) {
				const bits_type named = utils::named_bits<BitsEnum>(bits);
					if (!result.empty()) { result += " | "; }
				utils::append_bits<BitsEnum>(result, named);
				bits = static_cast<bits_type>(bits & static_cast<bits_type>(~named));
			}
		return result;
	}

	/// @brief Writes to_string of the set.
	template<class Char, class Traits, class BitsEnum>
	std::basic_ostream<Char, Traits>& operator<<(std::basic_ostream<Char, Traits>& stream, const flags<BitsEnum>& value) {
		return stream << to_string(value).c_str();
	}
} // namespace mstd

/**
 * @brief Operators |, &, ^ and ~ of the bits of an enum which give mstd::flags (Read | Write).
 * @details Use it after the enum, in its namespace (argument-dependent lookup finds the operators there):
 * enum class access : uint8_t { None = 0, Read = 1, Write = 2, All = 3 }; MSTD_FLAGS_OPERATORS(access)
 * @param bits_enum the enum
 */
#define MSTD_FLAGS_OPERATORS(bits_enum)                                                                               \
	[[nodiscard]] constexpr ::mstd::flags<bits_enum> operator|(const bits_enum bit, const bits_enum other) noexcept { \
		return ::mstd::flags<bits_enum>(bit) | other;                                                                 \
	}                                                                                                                 \
	[[nodiscard]] constexpr ::mstd::flags<bits_enum> operator&(const bits_enum bit, const bits_enum other) noexcept { \
		return ::mstd::flags<bits_enum>(bit) & other;                                                                 \
	}                                                                                                                 \
	[[nodiscard]] constexpr ::mstd::flags<bits_enum> operator^(const bits_enum bit, const bits_enum other) noexcept { \
		return ::mstd::flags<bits_enum>(bit) ^ other;                                                                 \
	}                                                                                                                 \
	[[nodiscard]] constexpr ::mstd::flags<bits_enum> operator~(const bits_enum bit) noexcept {                        \
		return ~::mstd::flags<bits_enum>(bit);                                                                        \
	}

/// @}

// in a module purview (see the .mpp files) it is defined by the module unit
#ifndef _MSTD_SPECIALIZATIONS_IN_MODULE_PURVIEW
#include <mstd/flags_specializations.hpp>
#endif
#endif
