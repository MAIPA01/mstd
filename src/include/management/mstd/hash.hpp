/*
 * mstd - Maipa's Standard Library
 *
 * Licensed under the BSD 3-Clause License with Attribution Requirement.
 * See the LICENSE file for details: https://github.com/MAIPA01/mstd/blob/main/LICENSE
 *
 * Copyright (c) 2025, Patryk Antosik (MAIPA01)
 */

#pragma once
#ifndef _MSTD_HASH_HPP_
#define _MSTD_HASH_HPP_

#include <mstd/config.hpp>

#include <mstd/types.hpp>

/**
 * @defgroup mstd_management_hash hash
 * @ingroup mstd_management
 * @brief Hash combining and transparent string hash (<mstd/hash.hpp>).
 * @{
 */
namespace mstd {
	/**
	 * @brief Transparent hash of strings for heterogeneous lookup.
	 *
	 * std::string, std::string_view and C strings get the same hash, so containers using string_hash and std::equal_to<>
	 * find std::string keys by std::string_view or "literal" without creating a temporary std::string.
	 */
	struct string_hash {
		/// @brief Marks the hash as transparent.
		using is_transparent = void;

		/// @brief Hash of the string.
		[[nodiscard]] size_t operator()(const std::string_view str) const noexcept { return std::hash<std::string_view>()(str); }
	};

	/// @brief Mixes hashes of the values into hash_value (boost::hash_combine formula).
	template<class T, class... Ts>
	void hash_append(size_t& hash_value, const T& value, const Ts&... values) {
		static constexpr size_t left_shift	 = 6;
		static constexpr size_t right_shift	 = 2;
		static constexpr size_t magic_number = 0x9E37'79B9;

		hash_value ^= std::hash<T>()(value) + magic_number + (hash_value << left_shift) + (hash_value >> right_shift);

			if constexpr (sizeof...(Ts) != 0) { hash_append(hash_value, values...); }
	}

	/// @brief Hash of all values.
	template<class T0, class T1, class... Ts>
	size_t hash_combine(const T0& value0, const T1& value1, const Ts&... values) {
		size_t hash_value = 0;
		hash_append(hash_value, value0, value1, values...);
		return hash_value;
	}

	/// @brief Mixes hashes of the range elements into seed.
	template<class Iter>
	void hash_range(size_t& seed, const Iter& begin, const Iter& end) {
			for (Iter i = begin; i != end; ++i) { hash_append(seed, *i); }
	}
} // namespace mstd

/// @}

#endif
