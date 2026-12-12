/*
 * mstd - Maipa's Standard Library
 *
 * Licensed under the BSD 3-Clause License with Attribution Requirement.
 * See the LICENSE file for details: https://github.com/MAIPA01/mstd/blob/main/LICENSE
 *
 * Copyright (c) 2025, Patryk Antosik (MAIPA01)
 */

#pragma once
#ifndef _MSTD_BIT_OPERATIONS_HPP_
	#define _MSTD_BIT_OPERATIONS_HPP_

	#include <mstd/config.hpp>

	#include <mstd/arithmetic_types.hpp>

/**
 * @defgroup mstd_arithmetic_bit_operations bit_operations
 * @ingroup mstd_arithmetic
 * @brief Bit manipulation (<mstd/bit_operations.hpp>).
 * @{
 */
namespace mstd {
	/// @brief Reverses the order of bytes (std::byteswap if available).
	#if _MSTD_HAS_CXX20
	template<integral T>
	#else
	template<class T, std::enable_if_t<std::is_integral_v<T>, bool> = true>
	#endif
	_MSTD_HOST_DEVICE constexpr T swap_endians(const T value) noexcept {
	#if _MSTD_HAS_BYTESWAP && !_MSTD_DEVICE_CODE
		return std::byteswap(value);
	#else
		// computed in uintmax_t, so small types are not promoted to (signed) int
		const auto in = static_cast<uintmax_t>(static_cast<std::make_unsigned_t<T> >(value));
		uintmax_t out = 0;
			for (size_t i = 0; i != sizeof(T); ++i) { out = (out << 8u) | ((in >> (i * 8u)) & 0xFFu); }
		return static_cast<T>(static_cast<std::make_unsigned_t<T> >(out));
	#endif
	}
} // namespace mstd

/// @}
#endif
