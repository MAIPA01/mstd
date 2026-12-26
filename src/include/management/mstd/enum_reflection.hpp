/*
 * mstd - Maipa's Standard Library
 *
 * Licensed under the BSD 3-Clause License with Attribution Requirement.
 * See the LICENSE file for details: https://github.com/MAIPA01/mstd/blob/main/LICENSE
 *
 * Copyright (c) 2025, Patryk Antosik (MAIPA01)
 */

// only with the reflection of C++26 (GCC 16 with -std=c++26 -freflection), empty otherwise: it is not included by
// <mstd/management.hpp> and <mstd/mstd.hpp> and it is not a part of the modules
#pragma once
#ifndef _MSTD_ENUM_REFLECTION_HPP_
#define _MSTD_ENUM_REFLECTION_HPP_

#include <mstd/config.hpp>

#include <mstd/enums.hpp>

#if _MSTD_HAS_REFLECTION
#include <algorithm>
#include <meta>
#include <span>
#include <string_view>
#include <type_traits>
#include <vector>

/**
 * @defgroup mstd_management_enum_reflection enum_reflection
 * @ingroup mstd_management
 * @brief Names and values of any enum from the reflection of C++26 (<mstd/enum_reflection.hpp>, GCC 16 with
 * -freflection).
 * @details With this header mstd::enum_values is known for every enum, so mstd::enum_range and mstd::enum_size have
 * exactly its enumerators, and to_string(flags) has names also for enums without their own to_string. Include it before
 * the first use of them (<mstd/enums.hpp>) in the program.
 * @{
 */
namespace mstd {
	namespace utils {
		/// @brief Different values of the enumerators of E, from the lowest.
		template<class E>
		consteval std::vector<E> reflected_enum_values() {
			std::vector<E> values;
				for (const std::meta::info enumerator : std::meta::enumerators_of(^^E)) {
					const E value = std::meta::extract<E>(enumerator);
						if (std::find(values.begin(), values.end(), value) == values.end()) { values.push_back(value); }
				}
			std::sort(values.begin(), values.end());
			return values;
		}
	} // namespace utils

	/// @brief Different values of the enumerators of E, from the lowest (one value for enumerators with the same value).
	template<class E>
	requires (std::is_enum_v<E> && utils::kind_of_enum<E>() == utils::enum_kind::Other)
	inline constexpr std::span<const E> enum_values<E> = std::define_static_array(utils::reflected_enum_values<E>());

	/**
	 * @brief Name of the first enumerator with the value, "UNKNOWN" for a value without an enumerator.
	 * @details For any enum, also without its own to_string: call it as mstd::to_string(value) (to_string(value) finds
	 * the to_string of the enum, if it has one).
	 */
	template<class E>
	requires (std::is_enum_v<E>)
	[[nodiscard]] constexpr std::string_view to_string(const E value) noexcept {
		template for (constexpr std::meta::info enumerator : std::define_static_array(std::meta::enumerators_of(^^E))) {
				if (value == [:enumerator:]) { return std::define_static_string(std::meta::identifier_of(enumerator)); }
		}
		return "UNKNOWN";
	}

	/// @brief Names of an enum without its own to_string.
	template<class E>
	requires (std::is_enum_v<E> && !utils::has_enum_to_string<E>::value)
	struct utils::enum_default_name<E> {
		/// @brief True if the names are known.
		static constexpr bool known = true;

		/// @brief Name of the value, "UNKNOWN" for a value without an enumerator.
		[[nodiscard]] static constexpr std::string_view get(const E value) noexcept { return mstd::to_string(value); }
	};
} // namespace mstd

/// @}
#endif

#endif
