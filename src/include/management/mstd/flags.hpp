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

	#include <mstd/management_types.hpp>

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
	template<class BitsEnum, std::enable_if_t<std::is_enum_v<BitsEnum>, bool> >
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
		explicit constexpr flags(const value_type flags) noexcept : _flags(flags) {}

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
		[[nodiscard]] constexpr bool contains(const flags other) const noexcept {
			return (_flags & other._flags) == other._flags;
		}

		/// @brief Raw bits.
		[[nodiscard]] constexpr value_type value() const noexcept { return _flags; }

		/// @brief Raw bits.
		[[nodiscard]] constexpr explicit operator value_type() const noexcept { return value(); }

		/// @brief Union of sets.
		[[nodiscard]] constexpr flags operator|(const flags other) const noexcept {
			return flags(static_cast<value_type>(_flags | other._flags));
		}

		/// @brief Intersection of sets.
		[[nodiscard]] constexpr flags operator&(const flags other) const noexcept {
			return flags(static_cast<value_type>(_flags & other._flags));
		}

		/// @brief Symmetric difference of sets.
		[[nodiscard]] constexpr flags operator^(const flags other) const noexcept {
			return flags(static_cast<value_type>(_flags ^ other._flags));
		}

		/// @brief Adds bits of other.
		constexpr flags& operator|=(const flags other) noexcept {
			_flags = static_cast<value_type>(_flags | other._flags);
			return *this;
		}

		/// @brief Keeps only bits also set in other.
		constexpr flags& operator&=(const flags other) noexcept {
			_flags = static_cast<value_type>(_flags & other._flags);
			return *this;
		}

		/// @brief Toggles bits of other.
		constexpr flags& operator^=(const flags other) noexcept {
			_flags = static_cast<value_type>(_flags ^ other._flags);
			return *this;
		}

		/// @brief Checks if sets are equal.
		[[nodiscard]] constexpr bool operator==(const flags other) const noexcept { return _flags == other._flags; }

		/// @brief Negation of operator==.
		[[nodiscard]] constexpr bool operator!=(const flags other) const noexcept { return !(*this == other); }

		/// @brief Complement of the set.
		[[nodiscard]] constexpr flags operator~() const noexcept {
			return flags(static_cast<value_type>(~static_cast<uintmax_t>(_flags) &
												 static_cast<uintmax_t>(std::numeric_limits<value_type>::max())));
		}

		/// @brief True if no bit is set.
		[[nodiscard]] constexpr bool operator!() const noexcept { return _flags == 0; }

		/// @brief True if any bit is set.
		[[nodiscard]] constexpr operator bool() const noexcept { return _flags != 0; }
	};

	/// @brief Set of two enum bits.
	#if _MSTD_HAS_CXX20
	template<class BitsEnum>
	requires (std::is_enum_v<BitsEnum>)
	#else
	template<class BitsEnum, std::enable_if_t<std::is_enum_v<BitsEnum>, bool> = true>
	#endif
	[[nodiscard]] constexpr flags<BitsEnum> operator|(const BitsEnum bit, const BitsEnum otherBit) noexcept {
		return flags<BitsEnum>(bit) | otherBit;
	}
} // namespace mstd

/// @}
#endif