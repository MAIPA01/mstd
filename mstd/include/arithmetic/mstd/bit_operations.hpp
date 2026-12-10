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

namespace mstd {
	// reverses the order of bytes (std::byteswap is used when available - C++23)
	#if _MSTD_HAS_CXX20
	template<integral T>
	#else
	template<class T, std::enable_if_t<std::is_integral_v<T>, bool> = true>
	#endif
	_MSTD_HOST_DEVICE constexpr T swap_endians(const T value) noexcept {
	#if _MSTD_HAS_BYTESWAP && !defined(__CUDA_ARCH__)
		return std::byteswap(value);
	#else
		using unsigned_type = std::make_unsigned_t<T>;
		const auto in		= static_cast<unsigned_type>(value);
		unsigned_type out	= 0;
			for (size_t i = 0; i != sizeof(T); ++i) {
				out = static_cast<unsigned_type>((out << 8u) | ((in >> (i * 8u)) & 0xFFu));
			}
		return static_cast<T>(out);
	#endif
	}
} // namespace mstd
#endif
