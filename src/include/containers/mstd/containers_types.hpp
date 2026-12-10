/*
 * mstd - Maipa's Standard Library
 *
 * Licensed under the BSD 3-Clause License with Attribution Requirement.
 * See the LICENSE file for details: https://github.com/MAIPA01/mstd/blob/main/LICENSE
 *
 * Copyright (c) 2025, Patryk Antosik (MAIPA01)
 */

#pragma once
#ifndef _MSTD_CONTAINERS_TYPES_HPP_
	#define _MSTD_CONTAINERS_TYPES_HPP_

	#include <mstd/config.hpp>

	#include <mstd/containers_utils.hpp>

/**
 * @defgroup mstd_containers_types containers_types
 * @ingroup mstd_containers
 * @brief Forward declarations and aliases of containers (<mstd/containers_types.hpp>).
 * @{
 */
namespace mstd {
	template<class T>
	class ordered_set;

	template<class Key, class T>
	class ordered_map;

	template<class Key, class T, template<class...> class Map = std::map>
	class bimap;

	/// @brief bimap using std::unordered_map.
	template<class Key, class T>
	using unordered_bimap = bimap<Key, T, std::unordered_map>;

	/// @brief bimap keeping the insertion order (ordered_map).
	template<class Key, class T>
	using ordered_bimap = bimap<Key, T, ordered_map>;

	template<class T>
	class stable_vector;
} // namespace mstd

/// @}
#endif