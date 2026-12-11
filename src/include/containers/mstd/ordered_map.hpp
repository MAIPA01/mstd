/*
 * mstd - Maipa's Standard Library
 *
 * Licensed under the BSD 3-Clause License with Attribution Requirement.
 * See the LICENSE file for details: https://github.com/MAIPA01/mstd/blob/main/LICENSE
 *
 * Copyright (c) 2025, Patryk Antosik (MAIPA01)
 */

#pragma once
#ifndef _MSTD_ORDERED_MAP_HPP_
	#define _MSTD_ORDERED_MAP_HPP_

	#include <mstd/config.hpp>

	#include <mstd/assert.hpp>
	#include <mstd/containers_types.hpp>

/**
 * @defgroup mstd_containers_ordered_map ordered_map
 * @ingroup mstd_containers
 * @brief Map keeping the insertion order (<mstd/ordered_map.hpp>).
 * @{
 */
namespace mstd {
	/**
	 * @brief Map which keeps the insertion order of keys (vector of pairs + hash map of indexes).
	 * @tparam Key type of keys (hashable)
	 * @tparam T type of mapped values
	 * @tparam Hash hash of keys, transparent for heterogeneous lookup (see string_hash)
	 * @tparam KeyEqual equality of keys, transparent for heterogeneous lookup (std::equal_to<>)
	 * @tparam Allocator allocator of pairs (rebound for the map of indexes)
	 */
	template<class Key, class T, class Hash, class KeyEqual, class Allocator>
	class ordered_map {
	public:
		/// @brief Type of keys.
		using key_type		 = remove_cvref_t<Key>;
		/// @brief Type of mapped values.
		using mapped_type	 = remove_cvref_t<T>;
		/// @brief Key-value pair.
		using value_type	 = std::pair<key_type, mapped_type>;
		/// @brief Hash of keys.
		using hasher		 = Hash;
		/// @brief Equality of keys.
		using key_equal		 = KeyEqual;
		/// @brief Allocator of pairs.
		using allocator_type = Allocator;

	private:
		/// @brief Storage of pairs.
		using _data_type = std::vector<value_type, allocator_type>;

	public:
		/// @brief Size and difference types.
		/// @{
		using size_type				 = typename _data_type::size_type;
		using difference_type		 = typename _data_type::difference_type;
		/// @}
		/// @brief Reference and pointer to a pair.
		/// @{
		using reference				 = value_type&;
		using const_reference		 = const value_type&;
		using pointer				 = typename std::allocator_traits<allocator_type>::pointer;
		using const_pointer			 = typename std::allocator_traits<allocator_type>::const_pointer;
		/// @}
		/// @brief Iterators over pairs in insertion order.
		/// @{
		using iterator				 = typename _data_type::iterator;
		using const_iterator		 = typename _data_type::const_iterator;
		using reverse_iterator		 = typename _data_type::reverse_iterator;
		using const_reverse_iterator = typename _data_type::const_reverse_iterator;
		/// @}

	private:
		/// @brief Map of indexes (uses the allocator rebound to its pairs).
		using _map_type = std::unordered_map<key_type, size_type, Hash, KeyEqual,
		  typename std::allocator_traits<allocator_type>::template rebind_alloc<std::pair<const key_type, size_type>>>;

		/// @brief Pairs in insertion order.
		_data_type _orderedElements;
		/// @brief Index of every key.
		_map_type _elementsMap;

		/// @brief True if K can be used in lookup functions: key_type, a type convertible to it or, with transparent Hash and KeyEqual (see string_hash), any comparable type.
		template<class K>
		static constexpr bool _is_key_v =
		  std::is_same_v<K, key_type> || std::is_convertible_v<const K&, key_type> || has_transparent_lookup_v<_map_type>;

		/// @brief Index of the pair of the key or size() if it is not in the map.
		template<class K>
		[[nodiscard]] _MSTD_CONSTEXPR20 size_type _index_of(const K& key) const {
				if constexpr (has_transparent_lookup_v<_map_type> || std::is_same_v<K, key_type>) {
					const auto it = _elementsMap.find(key);
					return it != _elementsMap.end() ? it->second : _orderedElements.size();
				}
				else { return _index_of(key_type(key)); }
		}

		/// @brief Recalculates indexes of keys from the given position.
		_MSTD_CONSTEXPR20 void _update_indexes(const size_type from) {
			static_assert(std::is_copy_constructible_v<key_type>, "Key is not copy constructible!");
				for (size_type i = from; i != _orderedElements.size(); ++i) { _elementsMap[_orderedElements[i].first] = i; }
		}

		/// @brief Inserts the pair before where.
		template<class UK, class U>
		_MSTD_CONSTEXPR20 mapped_type& _emplace(const_iterator where, UK&& key, U&& value) {
			return _insert(where, std::make_pair(std::forward<UK>(key), std::forward<U>(value)));
		}

		/// @brief Inserts the pair at the end (see _insert()).
		template<class UK, class U>
		_MSTD_CONSTEXPR20 mapped_type& _emplace_back(UK&& key, U&& value) {
			return _emplace(cend(), std::forward<UK>(key), std::forward<U>(value));
		}

		/// @brief Inserts the pair before where, an existing key is moved there and its value replaced.
		template<class U>
		_MSTD_CONSTEXPR20 mapped_type& _insert(const_iterator where, U&& value) {
			const auto whereOffset = static_cast<size_type>(std::distance(_orderedElements.cbegin(), where));
			const auto it		   = _elementsMap.find(value.first);
				if (it == _elementsMap.end()) {
					_orderedElements.insert(where, std::forward<U>(value));
					_update_indexes(whereOffset);
					return _orderedElements[whereOffset].second;
				}

			// existing pair gets the new value and is moved to where (no reallocation, value can be a reference to it)
			const size_type from = it->second, to = std::min(whereOffset, _orderedElements.size() - 1);
			_orderedElements[from] = std::forward<U>(value);
			utils::move_element(_orderedElements.begin(), from, to);
			_update_indexes(std::min(from, to));
			return _orderedElements[to].second;
		}

		/// @brief Inserts the pair at the end, an existing key is moved there and gets the new value.
		template<class U>
		_MSTD_CONSTEXPR20 mapped_type& _insert_back(U&& value) {
			return _insert(cend(), std::forward<U>(value));
		}

		/// @brief Value of the key, inserts a default value if the key is missing.
		template<class UK>
		[[nodiscard]] _MSTD_CONSTEXPR20 mapped_type& _at_with_construct(UK&& key) {
			auto it = find(key);
				if (it == end()) { return emplace_back(std::forward<UK>(key), mapped_type()); }
			return it->second;
		}

	public:
		/// @brief Empty map.
		_MSTD_CONSTEXPR20 ordered_map()								= default;

		/// @brief Copy and move constructors.
		/// @{
		_MSTD_CONSTEXPR20 ordered_map(const ordered_map& other)		= default;
		_MSTD_CONSTEXPR20 ordered_map(ordered_map&& other) noexcept = default;
		/// @}

		/// @brief Empty map using the allocator.
		_MSTD_CONSTEXPR20 explicit ordered_map(const allocator_type& alloc)
			: _orderedElements(alloc), _elementsMap(typename _map_type::allocator_type(alloc)) {}

		/// @brief Copy and move constructors using the allocator.
		/// @{
		_MSTD_CONSTEXPR20 ordered_map(const ordered_map& other, const allocator_type& alloc)
			: _orderedElements(other._orderedElements, alloc),
			  _elementsMap(other._elementsMap, typename _map_type::allocator_type(alloc)) {}

		_MSTD_CONSTEXPR20 ordered_map(ordered_map&& other, const allocator_type& alloc)
			: _orderedElements(std::move(other._orderedElements), alloc),
			  _elementsMap(std::move(other._elementsMap), typename _map_type::allocator_type(alloc)) {}

		/// @}

		/// @brief Map of the pairs in the given order.
		_MSTD_CONSTEXPR20 ordered_map(std::initializer_list<value_type> init, const allocator_type& alloc = allocator_type())
			: ordered_map(alloc) {
			insert_back(init.begin(), init.end());
		}

		/// @brief Map of the pairs from the range.
	#if _MSTD_HAS_CXX20
		template<iterator_of<value_type> Iter>
	#else
		template<class Iter, std::enable_if_t<is_iterator_of_v<Iter, value_type>, bool> = true>
	#endif
		_MSTD_CONSTEXPR20 ordered_map(Iter begin, Iter end, const allocator_type& alloc = allocator_type()) : ordered_map(alloc) {
			insert_back(begin, end);
		}

		/// @brief Destructor.
		_MSTD_CONSTEXPR20 ~ordered_map()									   = default;

		/// @brief Copy and move assignment.
		/// @{
		_MSTD_CONSTEXPR20 ordered_map& operator=(const ordered_map& other)	   = default;
		_MSTD_CONSTEXPR20 ordered_map& operator=(ordered_map&& other) noexcept = default;
		/// @}

		/// @brief Inserts the key and value before where, an existing key is moved there and its value replaced.
		/// @{
		_MSTD_CONSTEXPR20 mapped_type& emplace(const_iterator where, const key_type& key, const mapped_type& value) {
			return _emplace(where, key, value);
		}

		_MSTD_CONSTEXPR20 mapped_type& emplace(const_iterator where, key_type&& key, mapped_type&& value) {
			return _emplace(where, std::move(key), std::move(value));
		}

		/// @}

		/// @brief Inserts the key and value at the end, an existing key is moved there and gets the new value.
		/// @{
		_MSTD_CONSTEXPR20 mapped_type& emplace_back(const key_type& key, const mapped_type& value) {
			return _emplace_back(key, value);
		}

		_MSTD_CONSTEXPR20 mapped_type& emplace_back(key_type&& key, mapped_type&& value) {
			return _emplace_back(std::move(key), std::move(value));
		}

		/// @}

		/// @brief Inserts the pair before where, an existing key is moved there and its value replaced.
		/// @{
		_MSTD_CONSTEXPR20 mapped_type& insert(const_iterator where, const value_type& value) { return _insert(where, value); }

		_MSTD_CONSTEXPR20 mapped_type& insert(const_iterator where, value_type&& value) {
			/// @}
			return _insert(where, std::move(value));
		}

		/// @brief Inserts the pairs from the range before where.
	#if _MSTD_HAS_CXX20
		template<iterator_of<value_type> Iter>
	#else
		template<class Iter, std::enable_if_t<is_iterator_of_v<Iter, value_type>, bool> = true>
	#endif
		_MSTD_CONSTEXPR20 void insert(const_iterator where, Iter begin, Iter end) {
			size_type currWhereOffset = std::distance(_orderedElements.cbegin(), where);
				for (Iter iter = begin; iter != end; ++iter, ++currWhereOffset) {
					currWhereOffset = std::clamp<size_type>(currWhereOffset, 0, _orderedElements.size());
					insert(std::next(_orderedElements.begin(), currWhereOffset), *iter);
				}
		}

		/// @brief Inserts the pairs before where.
		_MSTD_CONSTEXPR20 void insert(const_iterator where, std::initializer_list<value_type> init) {
			insert(where, init.begin(), init.end());
		}

		/// @brief Inserts the pair at the end, an existing key is moved there and gets the new value.
		/// @{
		_MSTD_CONSTEXPR20 mapped_type& insert_back(const value_type& value) { return _insert_back(value); }

		_MSTD_CONSTEXPR20 mapped_type& insert_back(value_type&& value) { return _insert_back(std::move(value)); }

		/// @}

		/// @brief Inserts the pairs from the range at the end.
	#if _MSTD_HAS_CXX20
		template<iterator_of<value_type> Iter>
	#else
		template<class Iter, std::enable_if_t<is_iterator_of_v<Iter, value_type>, bool> = true>
	#endif
		_MSTD_CONSTEXPR20 void insert_back(Iter begin, Iter end) {
			insert(cend(), begin, end);
		}

		/// @brief Inserts the pairs at the end.
		_MSTD_CONSTEXPR20 void insert_back(std::initializer_list<value_type> init) { insert_back(init.begin(), init.end()); }

		/// @brief Removes the key if present (K: key_type, a type convertible to it or, with transparent Hash and KeyEqual (see string_hash), any comparable type).
		_MSTD_ENABLE_IF_TEMPLATE(K = key_type, _is_key_v<K>)

		_MSTD_CONSTEXPR20 void erase(const K& key) {
			const size_type elementOffset = _index_of(key);
				if (elementOffset == size()) { return; }
			// before the vector, key can be a reference to its element
			_elementsMap.erase(_orderedElements[elementOffset].first);
			_orderedElements.erase(std::next(_orderedElements.begin(), static_cast<difference_type>(elementOffset)));
			_update_indexes(elementOffset);
		}

		/// @brief Value of the key, asserts (and throws std::out_of_range) if it is missing (K: see erase()).
		/// @{
		_MSTD_ENABLE_IF_TEMPLATE(K = key_type, _is_key_v<K>)

		[[nodiscard]] _MSTD_CONSTEXPR20 const mapped_type& at(const K& key) const {
			const size_type idx = _index_of(key);
				if constexpr (fmt::is_formattable<K>::value) { mstd_assert(idx != size(), "Key '{}' not found", key); }
				else { mstd_assert(idx != size(), "Key not found"); }
			return _orderedElements.at(idx).second;
		}

		_MSTD_ENABLE_IF_TEMPLATE(K = key_type, _is_key_v<K>)

		[[nodiscard]] _MSTD_CONSTEXPR20 mapped_type& at(const K& key) {
			return const_cast<mapped_type&>(std::as_const(*this).at(key));
		}

		/// @}

		/// @brief Allocator of pairs.
		[[nodiscard]] _MSTD_CONSTEXPR20 allocator_type get_allocator() const noexcept { return _orderedElements.get_allocator(); }

		/// @brief Hash of keys.
		[[nodiscard]] _MSTD_CONSTEXPR20 hasher hash_function() const { return _elementsMap.hash_function(); }

		/// @brief Equality of keys.
		[[nodiscard]] _MSTD_CONSTEXPR20 key_equal key_eq() const { return _elementsMap.key_eq(); }

		/// @brief Number of pairs.
		[[nodiscard]] _MSTD_CONSTEXPR20 size_type size() const { return _elementsMap.size(); }

		/// @brief Checks if the map is empty.
		[[nodiscard]] _MSTD_CONSTEXPR20 bool empty() const { return _elementsMap.empty(); }

		/// @brief Checks if the key is in the map (K: see erase()).
		_MSTD_ENABLE_IF_TEMPLATE(K = key_type, _is_key_v<K>)

		[[nodiscard]] _MSTD_CONSTEXPR20 bool contains(const K& key) const { return _index_of(key) != size(); }

		/// @brief Iterator to the pair of the key or end() (K: see erase()).
		/// @{
		_MSTD_ENABLE_IF_TEMPLATE(K = key_type, _is_key_v<K>)

		[[nodiscard]] _MSTD_CONSTEXPR20 iterator find(const K& key) {
			return std::next(_orderedElements.begin(), static_cast<difference_type>(_index_of(key)));
		}

		_MSTD_ENABLE_IF_TEMPLATE(K = key_type, _is_key_v<K>)

		[[nodiscard]] _MSTD_CONSTEXPR20 const_iterator find(const K& key) const {
			return std::next(_orderedElements.cbegin(), static_cast<difference_type>(_index_of(key)));
		}

		/// @}

		/// @brief Removes all pairs.
		_MSTD_CONSTEXPR20 void clear() {
			_elementsMap.clear();
			_orderedElements.clear();
		}

		/// @brief Iterators over pairs in insertion order.
		/// @{
		[[nodiscard]] _MSTD_CONSTEXPR20 iterator begin() { return _orderedElements.begin(); }

		[[nodiscard]] _MSTD_CONSTEXPR20 iterator end() { return _orderedElements.end(); }

		[[nodiscard]] _MSTD_CONSTEXPR20 const_iterator begin() const { return _orderedElements.cbegin(); }

		[[nodiscard]] _MSTD_CONSTEXPR20 const_iterator end() const { return _orderedElements.cend(); }

		[[nodiscard]] _MSTD_CONSTEXPR20 const_iterator cbegin() const { return _orderedElements.cbegin(); }

		[[nodiscard]] _MSTD_CONSTEXPR20 const_iterator cend() const { return _orderedElements.cend(); }

		[[nodiscard]] _MSTD_CONSTEXPR20 reverse_iterator rbegin() { return _orderedElements.rbegin(); }

		[[nodiscard]] _MSTD_CONSTEXPR20 reverse_iterator rend() { return _orderedElements.rend(); }

		[[nodiscard]] _MSTD_CONSTEXPR20 const_reverse_iterator rbegin() const { return _orderedElements.crbegin(); }

		[[nodiscard]] _MSTD_CONSTEXPR20 const_reverse_iterator rend() const { return _orderedElements.crend(); }

		[[nodiscard]] _MSTD_CONSTEXPR20 const_reverse_iterator crbegin() const { return _orderedElements.crbegin(); }

		[[nodiscard]] _MSTD_CONSTEXPR20 const_reverse_iterator crend() const { return _orderedElements.crend(); }

		/// @}

		/// @brief Value of the key, a missing key is inserted with a default value (if it can be constructed).
		/// @{
		[[nodiscard]] _MSTD_CONSTEXPR20 mapped_type& operator[](const key_type& key) {
				if constexpr (std::is_default_constructible_v<mapped_type>) { return _at_with_construct(key); }
				else { return at(key); }
		}

		[[nodiscard]] _MSTD_CONSTEXPR20 mapped_type& operator[](key_type&& key) {
				if constexpr (std::is_default_constructible_v<mapped_type>) { return _at_with_construct(std::move(key)); }
				else { return at(key); }
		}

		/// @}

		/// @brief Value of the key, asserts (and throws std::out_of_range) if it is missing.
		[[nodiscard]] _MSTD_CONSTEXPR20 const mapped_type& operator[](const key_type& key) const { return at(key); }

		/// @brief Checks if both maps have the same pairs in the same order.
		[[nodiscard]] _MSTD_CONSTEXPR20 bool operator==(const ordered_map& other) const {
			return _orderedElements == other._orderedElements && _elementsMap == other._elementsMap;
		}

		/// @brief Negation of operator==.
		[[nodiscard]] _MSTD_CONSTEXPR20 bool operator!=(const ordered_map& other) const { return !(*this == other); }

	#if _MSTD_HAS_CXX20
		/// @brief Lexicographical comparison of pairs in insertion order.
		[[nodiscard]] constexpr auto operator<=>(const ordered_map& other) const {
			return _orderedElements <=> other._orderedElements;
		}
	#else
		/// @brief Lexicographical comparison of pairs in insertion order.
		/// @{
		[[nodiscard]] bool operator<(const ordered_map& other) const { return _orderedElements < other._orderedElements; }

		[[nodiscard]] bool operator<=(const ordered_map& other) const { return !(other < *this); }

		[[nodiscard]] bool operator>(const ordered_map& other) const { return other < *this; }

		[[nodiscard]] bool operator>=(const ordered_map& other) const { return !(*this < other); }

			/// @}
	#endif
	};
} // namespace mstd

/// @}
#endif