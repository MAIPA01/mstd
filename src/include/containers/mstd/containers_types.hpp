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
	  class Allocator = std::allocator<remove_cvref_t<T>>>
	class ordered_set;

	template<class Key, class T, class Hash = std::hash<remove_cvref_t<Key>>, class KeyEqual = std::equal_to<remove_cvref_t<Key>>,
	  class Allocator = std::allocator<std::pair<remove_cvref_t<Key>, remove_cvref_t<T>>>>
	class ordered_map;

	template<class T, class Allocator = std::allocator<remove_cvref_t<T>>>
	class stable_vector;

	template<class Key, class T, template<class...> class KeyMap, template<class...> class ValueMap = KeyMap>
	class base_bimap;

	namespace utils {
		/// @brief std::map template of the bimap alias.
		template<class Compare, class Allocator>
		struct bimap_map {
			/// @brief std::map of K to V with Compare and Allocator rebound to its pairs.
			template<class K, class V>
			using type =
			  std::map<K, V, Compare, typename std::allocator_traits<Allocator>::template rebind_alloc<std::pair<const K, V>>>;
		};

		/// @brief std::unordered_map template of the unordered_bimap alias.
		template<class Hash, class KeyEqual, class Allocator>
		struct bimap_unordered_map {
			/// @brief std::unordered_map of K to V with Hash, KeyEqual and Allocator rebound to its pairs.
			template<class K, class V>
			using type = std::unordered_map<K, V, Hash, KeyEqual,
			  typename std::allocator_traits<Allocator>::template rebind_alloc<std::pair<const K, V>>>;
		};

		/// @brief ordered_map template of the ordered_bimap alias.
		template<class Hash, class KeyEqual, class Allocator>
		struct bimap_ordered_map {
			/// @brief ordered_map of K to V with Hash, KeyEqual and Allocator rebound to its pairs.
			template<class K, class V>
			using type = ordered_map<K, V, Hash, KeyEqual,
			  typename std::allocator_traits<Allocator>::template rebind_alloc<std::pair<K, V>>>;
		};
	} // namespace utils

	/**
	 * @brief bimap using std::map (sorted keys and values).
	 * @tparam KeyCompare comparison of keys, transparent for heterogeneous lookup (std::less<>)
	 * @tparam ValueCompare comparison of values, transparent for heterogeneous lookup (std::less<>)
	 * @tparam Allocator allocator of pairs (rebound for both maps)
	 */
	template<class Key, class T, class KeyCompare = std::less<remove_cvref_t<Key>>,
	  class ValueCompare = std::less<remove_cvref_t<T>>,
	  class Allocator	 = std::allocator<std::pair<remove_cvref_t<Key>, remove_cvref_t<T>>>>
	using bimap = base_bimap<Key, T, utils::bimap_map<KeyCompare, Allocator>::template type,
	  utils::bimap_map<ValueCompare, Allocator>::template type>;

	/**
	 * @brief bimap using std::unordered_map.
	 * @tparam KeyHash, KeyEqual hash and equality of keys (transparent for heterogeneous lookup, C++20)
	 * @tparam ValueHash, ValueEqual hash and equality of values (transparent for heterogeneous lookup, C++20)
	 * @tparam Allocator allocator of pairs (rebound for both maps)
	 */
	template<class Key, class T, class KeyHash = std::hash<remove_cvref_t<Key>>,
	  class KeyEqual = std::equal_to<remove_cvref_t<Key>>, class ValueHash = std::hash<remove_cvref_t<T>>,
	  class ValueEqual = std::equal_to<remove_cvref_t<T>>,
	  class Allocator  = std::allocator<std::pair<remove_cvref_t<Key>, remove_cvref_t<T>>>>
	using unordered_bimap = base_bimap<Key, T, utils::bimap_unordered_map<KeyHash, KeyEqual, Allocator>::template type,
	  utils::bimap_unordered_map<ValueHash, ValueEqual, Allocator>::template type>;

	/**
	 * @brief bimap using ordered_map (keeps the insertion order in both maps).
	 * @tparam KeyHash, KeyEqual hash and equality of keys (transparent for heterogeneous lookup, C++20)
	 * @tparam ValueHash, ValueEqual hash and equality of values (transparent for heterogeneous lookup, C++20)
	 * @tparam Allocator allocator of pairs (rebound for both maps)
	 */
	template<class Key, class T, class KeyHash = std::hash<remove_cvref_t<Key>>,
	  class KeyEqual = std::equal_to<remove_cvref_t<Key>>, class ValueHash = std::hash<remove_cvref_t<T>>,
	  class ValueEqual = std::equal_to<remove_cvref_t<T>>,
	  class Allocator  = std::allocator<std::pair<remove_cvref_t<Key>, remove_cvref_t<T>>>>
	using ordered_bimap = base_bimap<Key, T, utils::bimap_ordered_map<KeyHash, KeyEqual, Allocator>::template type,
	  utils::bimap_ordered_map<ValueHash, ValueEqual, Allocator>::template type>;
} // namespace mstd

/// @}
#endif