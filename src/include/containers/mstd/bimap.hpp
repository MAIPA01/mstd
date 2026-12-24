/*
 * mstd - Maipa's Standard Library
 *
 * Licensed under the BSD 3-Clause License with Attribution Requirement.
 * See the LICENSE file for details: https://github.com/MAIPA01/mstd/blob/main/LICENSE
 *
 * Copyright (c) 2025, Patryk Antosik (MAIPA01)
 */

#pragma once
#ifndef _MSTD_BIMAP_HPP_
#define _MSTD_BIMAP_HPP_

#include <mstd/config.hpp>

#include <mstd/assert.hpp>
#include <mstd/containers_types.hpp>
#include <mstd/ordered_map.hpp>

/**
 * @defgroup mstd_containers_bimap bimap
 * @ingroup mstd_containers
 * @brief Bidirectional map (<mstd/bimap.hpp>).
 * @{
 */
namespace mstd {
	/**
	 * @brief Bidirectional map: keys and values are unique and both can be looked up.
	 * @tparam Key type of keys
	 * @tparam T type of values
	 * Use the aliases bimap (std::map), unordered_bimap (std::unordered_map) and ordered_bimap (ordered_map), which
	 * take the comparison or hash of keys and values and the allocator like the STL containers.
	 * @tparam KeyMap map template of key indexes, KeyMap<key, index> (std::map, std::unordered_map, ordered_map, ...)
	 * @tparam ValueMap map template of value indexes (KeyMap by default)
	 */
	template<class Key, class T, template<class...> class KeyMap, template<class...> class ValueMap>
	class base_bimap {
	public:
		/// @brief Type of keys.
		using key_type	  = remove_cvref_t<Key>;
		/// @brief Type of values.
		using mapped_type = remove_cvref_t<T>;
		/// @brief Key-value pair.
		using value_type  = std::pair<key_type, mapped_type>;
		/// @brief Allocator of pairs (the allocator of KeyMap rebound to value_type).
		using allocator_type =
		  typename std::allocator_traits<typename KeyMap<key_type, size_t>::allocator_type>::template rebind_alloc<value_type>;

	private:
		/// @brief Storage of pairs.
		using _data_type = std::vector<value_type, allocator_type>;

	public:
		/// @brief Size and difference types.
		/// @{
		using size_type				 = typename _data_type::size_type;
		using difference_type		 = typename _data_type::difference_type;
		/// @}
		/// @brief Reference and pointer to a pair (pairs are read-only through iterators).
		/// @{
		using reference				 = value_type&;
		using const_reference		 = const value_type&;
		using pointer				 = typename std::allocator_traits<allocator_type>::pointer;
		using const_pointer			 = typename std::allocator_traits<allocator_type>::const_pointer;
		/// @}
		/// @brief Read-only iterators over pairs in insertion order.
		/// @{
		using iterator				 = typename _data_type::const_iterator;
		using const_iterator		 = typename _data_type::const_iterator;
		using reverse_iterator		 = typename _data_type::const_reverse_iterator;
		using const_reverse_iterator = typename _data_type::const_reverse_iterator;
		/// @}

	private:
		/// @brief Maps of key and value indexes.
		/// @{
		using _map_type			 = KeyMap<key_type, size_type>;
		using _inverted_map_type = ValueMap<mapped_type, size_type>;

		/// @brief True if K can be used for key lookup: key_type, a type convertible to it or, if KeyMap has transparent
		/// lookup (e.g. std::map with std::less<>), any comparable type.
		template<class K>
		static constexpr bool _is_key_v =
		  std::is_same_v<K, key_type> || std::is_convertible_v<const K&, key_type> || has_transparent_lookup_v<_map_type>;

		/// @brief Same as _is_key_v for values.
		template<class V>
		static constexpr bool _is_value_v = std::is_same_v<V, mapped_type> || std::is_convertible_v<const V&, mapped_type> ||
											has_transparent_lookup_v<_inverted_map_type>;

		/// @brief Index of the pair of the key in map (keys or values) or size() if it is missing.
		template<class M, class K>
		[[nodiscard]] _MSTD_CONSTEXPR20 size_type _index_of(const M& map, const K& key) const {
				if constexpr (has_transparent_lookup_v<M> || std::is_same_v<K, typename M::key_type>) {
					const auto it = map.find(key);
					return it != map.end() ? it->second : _data.size();
				}
				else { return _index_of(map, typename M::key_type(key)); }
		}

		/// @}

		/// @brief Pairs in insertion order.
		_data_type _data;
		/// @brief Index of every key.
		_map_type _map;
		/// @brief Index of every value.
		_inverted_map_type _inverted_map;

		/// @brief Recalculates indexes of pairs from the given position.
		_MSTD_CONSTEXPR20 void _update_indexes(const size_type from) {
				for (size_type i = from; i != _data.size(); ++i) {
					_map[_data[i].first]		   = i;
					_inverted_map[_data[i].second] = i;
				}
		}

		/// @brief Removes the pair at the index.
		_MSTD_CONSTEXPR20 void _erase_at(const size_type idx) {
			// maps first, the key or value passed to erase() can be a reference to the erased pair
			_map.erase(_data[idx].first);
			_inverted_map.erase(_data[idx].second);
			_data.erase(std::next(_data.begin(), static_cast<difference_type>(idx)));
			_update_indexes(idx);
		}

		/// @brief Inserts the pair (see _insert()).
		template<class UK, class U>
		_MSTD_CONSTEXPR20 const mapped_type& _emplace(UK&& key, U&& value) {
			return _insert(std::make_pair(std::forward<UK>(key), std::forward<U>(value)));
		}

		/// @brief Inserts the pair, replacing pairs with the same key or the same value.
		template<class U>
		_MSTD_CONSTEXPR20 const mapped_type& _insert(U&& value) {
			const size_type old_size  = _data.size();
			const auto key_it		  = _map.find(value.first);
			const auto value_it		  = _inverted_map.find(value.second);
			const size_type key_idx	  = key_it != _map.end() ? key_it->second : old_size;
			const size_type value_idx = value_it != _inverted_map.end() ? value_it->second : old_size;
				if (key_idx == value_idx && key_idx != old_size) { return _data[key_idx].second; }

				// erase bigger index first, so the smaller one stays valid
				for (const size_type idx : { std::max(key_idx, value_idx), std::min(key_idx, value_idx) }) {
						if (idx == old_size) { continue; }
					_map.erase(_data[idx].first);
					_inverted_map.erase(_data[idx].second);
					_data.erase(std::next(_data.begin(), static_cast<difference_type>(idx)));
				}

			_data.push_back(std::forward<U>(value));
			_update_indexes(std::min(std::min(key_idx, value_idx), _data.size() - 1));
			return _data.back().second;
		}

		/// @brief Value of the key, inserts a default value if the key is missing.
		template<class UK>
		[[nodiscard]] _MSTD_CONSTEXPR20 const mapped_type& _at_with_construct(UK&& key) {
				if (!contains(key)) { return _emplace(std::forward<UK>(key), mapped_type()); }
			return at(key);
		}

	public:
		/// @brief Empty map.
		_MSTD_CONSTEXPR20 base_bimap() = default;

		/// @brief Empty map using the allocator.
		_MSTD_CONSTEXPR20 explicit base_bimap(const allocator_type& alloc)
			: _data(alloc), _map(typename _map_type::allocator_type(alloc)),
			  _inverted_map(typename _inverted_map_type::allocator_type(alloc)) {}

		/// @brief Copy and move constructors.
		/// @{
		_MSTD_CONSTEXPR20 base_bimap(const base_bimap& other)	  = default;
		_MSTD_CONSTEXPR20 base_bimap(base_bimap&& other) noexcept = default;

		/// @}

		/// @brief Copy and move constructors using the allocator.
		/// @{
		_MSTD_CONSTEXPR20 base_bimap(const base_bimap& other, const allocator_type& alloc)
			: _data(other._data, alloc), _map(other._map, typename _map_type::allocator_type(alloc)),
			  _inverted_map(other._inverted_map, typename _inverted_map_type::allocator_type(alloc)) {}

		_MSTD_CONSTEXPR20 base_bimap(base_bimap&& other, const allocator_type& alloc)
			: _data(std::move(other._data), alloc), _map(std::move(other._map), typename _map_type::allocator_type(alloc)),
			  _inverted_map(std::move(other._inverted_map), typename _inverted_map_type::allocator_type(alloc)) {}

		/// @}

		/// @brief Map of the pairs (later pairs replace conflicting ones).
		_MSTD_CONSTEXPR20 base_bimap(std::initializer_list<value_type> init, const allocator_type& alloc = allocator_type())
			: base_bimap(alloc) {
			insert(init.begin(), init.end());
		}

		/// @brief Map of the pairs from the range (later pairs replace conflicting ones).
#if _MSTD_HAS_CXX20
		template<iterator_of<value_type> Iter>
#else
		template<class Iter, std::enable_if_t<is_iterator_of_v<Iter, value_type>, bool> = true>
#endif
		_MSTD_CONSTEXPR20 base_bimap(Iter begin, Iter end, const allocator_type& alloc = allocator_type()) : base_bimap(alloc) {
			insert(begin, end);
		}

		/// @brief Destructor.
		_MSTD_CONSTEXPR20 ~base_bimap()										 = default;

		/// @brief Copy and move assignment.
		/// @{
		_MSTD_CONSTEXPR20 base_bimap& operator=(const base_bimap& other)	 = default;
		_MSTD_CONSTEXPR20 base_bimap& operator=(base_bimap&& other) noexcept = default;
		/// @}

		/// @brief Inserts the key and value, replacing pairs with the same key or the same value.
		/// @{
		_MSTD_CONSTEXPR20 const mapped_type& emplace(const key_type& key, const mapped_type& value) {
			return _emplace(key, value);
		}

		_MSTD_CONSTEXPR20 const mapped_type& emplace(key_type&& key, mapped_type&& value) {
			return _emplace(std::move(key), std::move(value));
		}

		/// @}

		/// @brief Inserts the pair, replacing pairs with the same key or the same value.
		/// @{
		_MSTD_CONSTEXPR20 const mapped_type& insert(const value_type& value) { return _insert(value); }

		_MSTD_CONSTEXPR20 const mapped_type& insert(value_type&& value) { return _insert(std::move(value)); }

		/// @}

		/// @brief Inserts the pairs from the range.
#if _MSTD_HAS_CXX20
		template<iterator_of<value_type> Iter>
#else
		template<class Iter, std::enable_if_t<is_iterator_of_v<Iter, value_type>, bool> = true>
#endif
		_MSTD_CONSTEXPR20 void insert(Iter begin, Iter end) {
				for (Iter iter = begin; iter != end; ++iter) { insert(*iter); }
		}

		/// @brief Removes the pair of the key if present (K: key_type, a type convertible to it or any comparable type
		/// if Map has transparent lookup).
		_MSTD_ENABLE_IF_TEMPLATE(K = key_type, _is_key_v<K>)

		_MSTD_CONSTEXPR20 void erase(const K& key) {
			const size_type idx = _index_of(_map, key);
				if (idx != size()) { _erase_at(idx); }
		}

		/// @brief Removes the pair of the value if present (V: like K in erase()).
		_MSTD_ENABLE_IF_TEMPLATE(V = mapped_type, _is_value_v<V>)

		_MSTD_CONSTEXPR20 void erase_value(const V& value) {
			const size_type idx = _index_of(_inverted_map, value);
				if (idx != size()) { _erase_at(idx); }
		}

		/// @brief Value of the key, asserts (and throws std::out_of_range) if it is missing (K: see erase()).
		_MSTD_ENABLE_IF_TEMPLATE(K = key_type, _is_key_v<K>)

		[[nodiscard]] _MSTD_CONSTEXPR20 const mapped_type& at(const K& key) const {
			const size_type idx = _index_of(_map, key);
				if constexpr (fmt::is_formattable<K>::value) { mstd_assert(idx != size(), "Key '{}' not found", key); }
				else { mstd_assert(idx != size(), "Key not found"); }
			return _data.at(idx).second;
		}

		/// @brief Key of the value, asserts (and throws std::out_of_range) if it is missing (V: see erase_value()).
		_MSTD_ENABLE_IF_TEMPLATE(V = mapped_type, _is_value_v<V>)

		[[nodiscard]] _MSTD_CONSTEXPR20 const key_type& at_value(const V& value) const {
			const size_type idx = _index_of(_inverted_map, value);
				if constexpr (fmt::is_formattable<V>::value) { mstd_assert(idx != size(), "Value '{}' not found", value); }
				else { mstd_assert(idx != size(), "Value not found"); }
			return _data.at(idx).first;
		}

		/// @brief Allocator of pairs.
		[[nodiscard]] _MSTD_CONSTEXPR20 allocator_type get_allocator() const noexcept { return _data.get_allocator(); }

		/// @brief Number of pairs.
		[[nodiscard]] _MSTD_CONSTEXPR20 size_type size() const { return _data.size(); }

		/// @brief Checks if the map is empty.
		[[nodiscard]] _MSTD_CONSTEXPR20 bool empty() const { return _data.empty(); }

		/// @brief Checks if the key is in the map (K: see erase()).
		_MSTD_ENABLE_IF_TEMPLATE(K = key_type, _is_key_v<K>)

		[[nodiscard]] _MSTD_CONSTEXPR20 bool contains(const K& key) const { return _index_of(_map, key) != size(); }

		/// @brief Checks if the value is in the map (V: see erase_value()).
		_MSTD_ENABLE_IF_TEMPLATE(V = mapped_type, _is_value_v<V>)

		[[nodiscard]] _MSTD_CONSTEXPR20 bool contains_value(const V& value) const {
			return _index_of(_inverted_map, value) != size();
		}

		/// @brief Iterator to the pair of the key or end() (K: see erase()).
		_MSTD_ENABLE_IF_TEMPLATE(K = key_type, _is_key_v<K>)

		[[nodiscard]] _MSTD_CONSTEXPR20 const_iterator find(const K& key) const {
			return std::next(_data.cbegin(), static_cast<difference_type>(_index_of(_map, key)));
		}

		/// @brief Iterator to the pair of the value or end() (V: see erase_value()).
		_MSTD_ENABLE_IF_TEMPLATE(V = mapped_type, _is_value_v<V>)

		[[nodiscard]] _MSTD_CONSTEXPR20 const_iterator find_value(const V& value) const {
			return std::next(_data.cbegin(), static_cast<difference_type>(_index_of(_inverted_map, value)));
		}

		/// @brief Removes all pairs.
		_MSTD_CONSTEXPR20 void clear() {
			_data.clear();
			_map.clear();
			_inverted_map.clear();
		}

		/// @brief Read-only iterators over pairs in insertion order.
		/// @{
		[[nodiscard]] _MSTD_CONSTEXPR20 iterator begin() { return _data.begin(); }

		[[nodiscard]] _MSTD_CONSTEXPR20 iterator end() { return _data.end(); }

		[[nodiscard]] _MSTD_CONSTEXPR20 const_iterator begin() const { return _data.cbegin(); }

		[[nodiscard]] _MSTD_CONSTEXPR20 const_iterator end() const { return _data.cend(); }

		[[nodiscard]] _MSTD_CONSTEXPR20 const_iterator cbegin() const { return _data.cbegin(); }

		[[nodiscard]] _MSTD_CONSTEXPR20 const_iterator cend() const { return _data.cend(); }

		[[nodiscard]] _MSTD_CONSTEXPR20 reverse_iterator rbegin() { return _data.rbegin(); }

		[[nodiscard]] _MSTD_CONSTEXPR20 reverse_iterator rend() { return _data.rend(); }

		[[nodiscard]] _MSTD_CONSTEXPR20 const_reverse_iterator rbegin() const { return _data.crbegin(); }

		[[nodiscard]] _MSTD_CONSTEXPR20 const_reverse_iterator rend() const { return _data.crend(); }

		[[nodiscard]] _MSTD_CONSTEXPR20 const_reverse_iterator crbegin() const { return _data.crbegin(); }

		[[nodiscard]] _MSTD_CONSTEXPR20 const_reverse_iterator crend() const { return _data.crend(); }

		/// @}

		/**
		 * @brief Value of the key, a missing key is inserted with a default value (if it can be constructed).
		 * @note Values are read-only (changing them would break the inverted map), use insert() to change them.
		 */
		/// @{
		[[nodiscard]] _MSTD_CONSTEXPR20 const mapped_type& operator[](const key_type& key) {
				if constexpr (std::is_default_constructible_v<mapped_type>) { return _at_with_construct(key); }
				else { return at(key); }
		}

		[[nodiscard]] _MSTD_CONSTEXPR20 const mapped_type& operator[](key_type&& key) {
				if constexpr (std::is_default_constructible_v<mapped_type>) { return _at_with_construct(std::move(key)); }
				else { return at(key); }
		}

		/// @}

		/// @brief Value of the key, asserts (and throws std::out_of_range) if it is missing.
		[[nodiscard]] _MSTD_CONSTEXPR20 const mapped_type& operator[](const key_type& key) const { return at(key); }

		/// @brief Checks if both maps have the same pairs in the same order.
		_MSTD_CONSTEXPR20 bool operator==(const base_bimap& other) const {
			return _data == other._data; // the maps hold only the positions of the pairs
		}

		/// @brief Negation of operator==.
		_MSTD_CONSTEXPR20 bool operator!=(const base_bimap& other) const { return !(*this == other); }

#if _MSTD_HAS_CXX20
		/// @brief Lexicographical comparison of pairs in insertion order.
		[[nodiscard]] constexpr auto operator<=>(const base_bimap& other) const { return _data <=> other._data; }
#else
		/// @brief Lexicographical comparison of pairs in insertion order.
		/// @{
		[[nodiscard]] bool operator<(const base_bimap& other) const { return _data < other._data; }

		[[nodiscard]] bool operator<=(const base_bimap& other) const { return !(other < *this); }

		[[nodiscard]] bool operator>(const base_bimap& other) const { return other < *this; }

		[[nodiscard]] bool operator>=(const base_bimap& other) const { return !(*this < other); }

		/// @}
#endif
	};
} // namespace mstd

/// @}

#endif
