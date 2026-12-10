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
	template<class T, class Hash = std::hash<remove_cvref_t<T>>, class KeyEqual = std::equal_to<remove_cvref_t<T>>,
	  template<class> class Allocator = std::allocator>
	class ordered_set;

	template<class Key, class T, class Hash = std::hash<remove_cvref_t<Key>>, class KeyEqual = std::equal_to<remove_cvref_t<Key>>,
	  template<class> class Allocator = std::allocator>
	class ordered_map;

	namespace utils {
		template<class Pt, class Allocator>
		struct bimap_map {
			template<class Key, class T>
			using type = std::map<Key, T, Pt, Allocator>;
		};

		template<class Hash, class KeyEqual, class Allocator>
		struct bimap_unordered_map {
			template<class Key, class T>
			using type = std::unordered_map<Key, T, Hash, KeyEqual, Allocator>;
		};

		template<class Hash, class KeyEqual, template<class> class Allocator>
		struct bimap_ordered_map {
			template<class Key, class T>
			using type = ordered_map<Key, T, Hash, KeyEqual, Allocator>;
		};
	} // namespace utils

	template<class Key, class T, template<class...> class Map>
	class base_bimap;

	template<class Key, class T, class Pt, class Allocator>
	using bimap = base_bimap<Key, T, utils::bimap_map<Pt, Allocator>::template type>;

	/// @brief bimap using std::unordered_map.
	template<class Key, class T, class Hash = std::hash<remove_cvref_t<T>>, class KeyEqual = std::equal_to<remove_cvref_t<T>>,
	  class Allocator = std::allocator<std::pair<const Key, T>>>
	using unordered_bimap = base_bimap<Key, T, utils::bimap_unordered_map<Hash, KeyEqual, Allocator>::template type>;

	/// @brief bimap keeping the insertion order (ordered_map).
	template<class Key, class T, class Hash = std::hash<remove_cvref_t<T>>, class KeyEqual = std::equal_to<remove_cvref_t<T>>,
	  template<class> class Allocator = std::allocator>
	using ordered_bimap = base_bimap<Key, T, utils::bimap_ordered_map<Hash, KeyEqual, Allocator>::template type>;

	template<class T, template<class> class Allocator = std::allocator>
	class stable_vector;
} // namespace mstd

/// @}
#endif