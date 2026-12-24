/*
 * mstd - Maipa's Standard Library
 *
 * Licensed under the BSD 3-Clause License with Attribution Requirement.
 * See the LICENSE file for details: https://github.com/MAIPA01/mstd/blob/main/LICENSE
 *
 * Copyright (c) 2025, Patryk Antosik (MAIPA01)
 */

#pragma once
#ifndef _MSTD_ORDERED_SET_HPP_
#define _MSTD_ORDERED_SET_HPP_

#include <mstd/config.hpp>

#include <mstd/containers_types.hpp>

/**
 * @defgroup mstd_containers_ordered_set ordered_set
 * @ingroup mstd_containers
 * @brief Set keeping the insertion order (<mstd/ordered_set.hpp>).
 * @{
 */
namespace mstd {
	/**
	 * @brief Set of unique values which keeps the insertion order (vector + hash map of indexes).
	 * @tparam T type of values (hashable)
	 * @tparam Hash hash of values, transparent for heterogeneous lookup (see string_hash)
	 * @tparam KeyEqual equality of values, transparent for heterogeneous lookup (std::equal_to<>)
	 * @tparam Allocator allocator of values (rebound for the map of indexes)
	 */
	template<class T, class Hash, class KeyEqual, class Allocator>
	class ordered_set {
	public:
		/// @brief Type of values (and keys, like in std::unordered_set).
		/// @{
		using key_type		 = remove_cvref_t<T>;
		using value_type	 = key_type;
		/// @}
		/// @brief Hash of values.
		using hasher		 = Hash;
		/// @brief Equality of values.
		using key_equal		 = KeyEqual;
		/// @brief Allocator of values.
		using allocator_type = Allocator;

	private:
		/// @brief Storage of values.
		using _data_type = std::vector<value_type, allocator_type>;

	public:
		/// @brief Size and difference types.
		/// @{
		using size_type				 = typename _data_type::size_type;
		using difference_type		 = typename _data_type::difference_type;
		/// @}
		/// @brief Reference and pointer to a value.
		/// @{
		using reference				 = value_type&;
		using const_reference		 = const value_type&;
		using pointer				 = typename std::allocator_traits<allocator_type>::pointer;
		using const_pointer			 = typename std::allocator_traits<allocator_type>::const_pointer;
		/// @}
		/// @brief Iterators over values in insertion order.
		/// @{
		using iterator				 = typename _data_type::iterator;
		using const_iterator		 = typename _data_type::const_iterator;
		using reverse_iterator		 = typename _data_type::reverse_iterator;
		using const_reverse_iterator = typename _data_type::const_reverse_iterator;
		/// @}

	private:
		/// @brief Map of indexes (uses the allocator rebound to its pairs).
		using _map_type = std::unordered_map<value_type, size_type, Hash, KeyEqual,
		  typename std::allocator_traits<allocator_type>::template rebind_alloc<std::pair<const value_type, size_type>>>;

		/// @brief Values in insertion order.
		_data_type _ordered_elements;
		/// @brief Index of every value.
		_map_type _elements_map;

		/// @brief True if K can be used in lookup functions: value_type, a type convertible to it or, with transparent
		/// Hash and KeyEqual (see string_hash), any comparable type.
		template<class K>
		static constexpr bool _is_key_v =
		  std::is_same_v<K, value_type> || std::is_convertible_v<const K&, value_type> || has_transparent_lookup_v<_map_type>;

		/// @brief Index of the value or size() if it is not in the set.
		template<class K>
		[[nodiscard]] _MSTD_CONSTEXPR20 size_type _index_of(const K& item) const {
				if constexpr (has_transparent_lookup_v<_map_type> || std::is_same_v<K, value_type>) {
					const auto it = _elements_map.find(item);
					return it != _elements_map.end() ? it->second : _ordered_elements.size();
				}
				else { return _index_of(value_type(item)); }
		}

		/// @brief Recalculates indexes of values from the given position.
		_MSTD_CONSTEXPR20 void _update_indexes(const size_type from) {
			static_assert(std::is_copy_constructible_v<value_type>, "Is not copy constructible");
				for (size_type i = from; i != _ordered_elements.size(); ++i) { _elements_map[_ordered_elements[i]] = i; }
		}

		/// @brief Inserts the value before where, an existing value is moved there.
		template<class U>
		_MSTD_CONSTEXPR20 value_type& _insert(const_iterator where, U&& item) {
			const auto where_offset = static_cast<size_type>(std::distance(_ordered_elements.cbegin(), where));
			const auto it			= _elements_map.find(item);
				if (it == _elements_map.end()) {
					_ordered_elements.insert(where, std::forward<U>(item));
					_update_indexes(where_offset);
					return _ordered_elements[where_offset];
				}

			// existing value is moved to where (no reallocation, item can be a reference to an element)
			const size_type from = it->second, to = std::min(where_offset, _ordered_elements.size() - 1);
			utils::move_element(_ordered_elements.begin(), from, to);
			_update_indexes(std::min(from, to));
			return _ordered_elements[to];
		}

		/// @brief Inserts the value at the end, an existing value is moved there.
		template<class U>
		_MSTD_CONSTEXPR20 value_type& _insert_back(U&& item) {
			return insert(cend(), std::forward<U>(item));
		}

	public:
		/// @brief Empty set.
		_MSTD_CONSTEXPR20 ordered_set()								= default;

		/// @brief Copy and move constructors.
		/// @{
		_MSTD_CONSTEXPR20 ordered_set(const ordered_set& other)		= default;
		_MSTD_CONSTEXPR20 ordered_set(ordered_set&& other) noexcept = default;
		/// @}

		/// @brief Empty set using the allocator.
		_MSTD_CONSTEXPR20 explicit ordered_set(const allocator_type& alloc)
			: _ordered_elements(alloc), _elements_map(typename _map_type::allocator_type(alloc)) {}

		/// @brief Copy and move constructors using the allocator.
		/// @{
		_MSTD_CONSTEXPR20 ordered_set(const ordered_set& other, const allocator_type& alloc)
			: _ordered_elements(other._ordered_elements, alloc),
			  _elements_map(other._elements_map, typename _map_type::allocator_type(alloc)) {}

		_MSTD_CONSTEXPR20 ordered_set(ordered_set&& other, const allocator_type& alloc)
			: _ordered_elements(std::move(other._ordered_elements), alloc),
			  _elements_map(std::move(other._elements_map), typename _map_type::allocator_type(alloc)) {}

		/// @}

		/// @brief Set of the values in the given order (duplicates are skipped).
		_MSTD_CONSTEXPR20 ordered_set(std::initializer_list<value_type> init, const allocator_type& alloc = allocator_type())
			: ordered_set(alloc) {
			insert_back(init.begin(), init.end());
		}

		/// @brief Set of the values from the range (duplicates are skipped).
#if _MSTD_HAS_CXX20
		template<iterator_of<value_type> Iter>
#else
		template<class Iter, std::enable_if_t<is_iterator_of_v<Iter, value_type>, bool> = true>
#endif
		_MSTD_CONSTEXPR20 ordered_set(Iter begin, Iter end, const allocator_type& alloc = allocator_type()) : ordered_set(alloc) {
			insert_back(begin, end);
		}

		/// @brief Destructor.
		_MSTD_CONSTEXPR20 ~ordered_set()									   = default;

		/// @brief Copy and move assignment.
		/// @{
		_MSTD_CONSTEXPR20 ordered_set& operator=(const ordered_set& other)	   = default;
		_MSTD_CONSTEXPR20 ordered_set& operator=(ordered_set&& other) noexcept = default;
		/// @}

		/// @brief Constructs a value before where (an existing value is moved there).
#if _MSTD_HAS_CXX20
		template<class... Args>
#else
		template<class... Args, std::enable_if_t<std::is_constructible_v<value_type, Args...>, bool> = true>
#endif
		_MSTD_CONSTEXPR20 value_type& emplace(const_iterator where,
		  Args&&... args) _MSTD_REQUIRES((std::constructible_from<value_type, Args...>)) {
			return _insert(where, value_type(std::forward<Args>(args)...));
		}

		/// @brief Constructs a value at the end (an existing value is moved there).
#if _MSTD_HAS_CXX20
		template<class... Args>
#else
		template<class... Args, std::enable_if_t<std::is_constructible_v<value_type, Args...>, bool> = true>
#endif
		_MSTD_CONSTEXPR20 value_type& emplace_back(
		  Args&&... args
		) _MSTD_REQUIRES((std::constructible_from<value_type, Args...>)) {
			return emplace(cend(), std::forward<Args>(args)...);
		}

		/// @brief Inserts the value before where (an existing value is moved there).
		/// @{
		_MSTD_CONSTEXPR20 value_type& insert(const_iterator where, value_type&& item) { return _insert(where, std::move(item)); }

		_MSTD_CONSTEXPR20 value_type& insert(const_iterator where, const value_type& item) { return _insert(where, item); }

		/// @}

		/// @brief Inserts the values from the range before where.
#if _MSTD_HAS_CXX20
		template<iterator_of<value_type> Iter>
#else
		template<class Iter, std::enable_if_t<is_iterator_of_v<Iter, value_type>, bool> = true>
#endif
		_MSTD_CONSTEXPR20 void insert(const_iterator where, Iter begin, Iter end) {
			size_type curr_where_offset = std::distance(_ordered_elements.cbegin(), where);
				for (Iter iter = begin; iter != end; ++iter, ++curr_where_offset) {
					curr_where_offset = std::clamp<size_type>(curr_where_offset, 0, _ordered_elements.size());
					insert(std::next(_ordered_elements.begin(), curr_where_offset), *iter);
				}
		}

		/// @brief Inserts the values before where.
		_MSTD_CONSTEXPR20 void insert(const_iterator where, std::initializer_list<value_type> init) {
			insert(where, init.begin(), init.end());
		}

		/// @brief Inserts the value at the end, an existing value is moved there.
		/// @{
		_MSTD_CONSTEXPR20 value_type& insert_back(const value_type& item) { return _insert_back(item); }

		_MSTD_CONSTEXPR20 value_type& insert_back(value_type&& item) { return _insert_back(std::move(item)); }

		/// @}

		/// @brief Appends the values from the range.
#if _MSTD_HAS_CXX20
		template<iterator_of<value_type> Iter>
#else
		template<class Iter, std::enable_if_t<is_iterator_of_v<Iter, value_type>, bool> = true>
#endif
		_MSTD_CONSTEXPR20 void insert_back(Iter begin, Iter end) {
			insert(cend(), begin, end);
		}

		/// @brief Appends the values.
		_MSTD_CONSTEXPR20 void insert_back(std::initializer_list<value_type> init) { insert_back(init.begin(), init.end()); }

		/// @brief Removes the value if present (K: value_type, a type convertible to it or any comparable type with
		/// transparent Hash and KeyEqual).
		_MSTD_ENABLE_IF_TEMPLATE(K = value_type, _is_key_v<K>)

		_MSTD_CONSTEXPR20 void erase(const K& item) {
			const size_type element_offset = _index_of(item);
				if (element_offset == size()) { return; }
			// before the vector, item can be a reference to its element
			_elements_map.erase(_ordered_elements[element_offset]);
			_ordered_elements.erase(std::next(_ordered_elements.begin(), static_cast<difference_type>(element_offset)));
			_update_indexes(element_offset);
		}

		/// @brief Checks if the value is in the set (K: see erase()).
		_MSTD_ENABLE_IF_TEMPLATE(K = value_type, _is_key_v<K>)

		[[nodiscard]] _MSTD_CONSTEXPR20 bool contains(const K& item) const { return _index_of(item) != size(); }

		/// @brief Iterator to the value or end() (K: see erase()).
		/// @{
		_MSTD_ENABLE_IF_TEMPLATE(K = value_type, _is_key_v<K>)

		[[nodiscard]] _MSTD_CONSTEXPR20 iterator find(const K& item) {
			return std::next(_ordered_elements.begin(), static_cast<difference_type>(_index_of(item)));
		}

		_MSTD_ENABLE_IF_TEMPLATE(K = value_type, _is_key_v<K>)

		[[nodiscard]] _MSTD_CONSTEXPR20 const_iterator find(const K& item) const {
			return std::next(_ordered_elements.cbegin(), static_cast<difference_type>(_index_of(item)));
		}

		/// @}

		/// @brief Allocator of values.
		[[nodiscard]] _MSTD_CONSTEXPR20 allocator_type get_allocator() const noexcept {
			return _ordered_elements.get_allocator();
		}

		/// @brief Hash of values.
		[[nodiscard]] _MSTD_CONSTEXPR20 hasher hash_function() const { return _elements_map.hash_function(); }

		/// @brief Equality of values.
		[[nodiscard]] _MSTD_CONSTEXPR20 key_equal key_eq() const { return _elements_map.key_eq(); }

		/// @brief Number of values.
		[[nodiscard]] _MSTD_CONSTEXPR20 size_type size() const { return _ordered_elements.size(); }

		/// @brief Checks if the set is empty.
		[[nodiscard]] _MSTD_CONSTEXPR20 bool empty() const { return _ordered_elements.empty(); }

		/// @brief Removes all values.
		_MSTD_CONSTEXPR20 void clear() {
			_ordered_elements.clear();
			_elements_map.clear();
		}

		/// @brief First value.
		/// @{
		[[nodiscard]] _MSTD_CONSTEXPR20 value_type& front() { return _ordered_elements.front(); }

		[[nodiscard]] _MSTD_CONSTEXPR20 const value_type& front() const { return _ordered_elements.front(); }

		/// @}

		/// @brief Last value.
		/// @{
		[[nodiscard]] _MSTD_CONSTEXPR20 value_type& back() { return _ordered_elements.back(); }

		[[nodiscard]] _MSTD_CONSTEXPR20 const value_type& back() const { return _ordered_elements.back(); }

		/// @}

		/// @brief Value at the index (bounds checked).
		/// @{
		[[nodiscard]] _MSTD_CONSTEXPR20 value_type& at(const size_type idx) { return _ordered_elements.at(idx); }

		[[nodiscard]] _MSTD_CONSTEXPR20 const value_type& at(const size_type idx) const { return _ordered_elements.at(idx); }

		/// @}

		/// @brief Iterators over values in insertion order.
		/// @{
		[[nodiscard]] _MSTD_CONSTEXPR20 iterator begin() { return _ordered_elements.begin(); }

		[[nodiscard]] _MSTD_CONSTEXPR20 iterator end() { return _ordered_elements.end(); }

		[[nodiscard]] _MSTD_CONSTEXPR20 const_iterator begin() const { return _ordered_elements.cbegin(); }

		[[nodiscard]] _MSTD_CONSTEXPR20 const_iterator end() const { return _ordered_elements.cend(); }

		[[nodiscard]] _MSTD_CONSTEXPR20 const_iterator cbegin() const { return _ordered_elements.cbegin(); }

		[[nodiscard]] _MSTD_CONSTEXPR20 const_iterator cend() const { return _ordered_elements.cend(); }

		[[nodiscard]] _MSTD_CONSTEXPR20 reverse_iterator rbegin() { return _ordered_elements.rbegin(); }

		[[nodiscard]] _MSTD_CONSTEXPR20 reverse_iterator rend() { return _ordered_elements.rend(); }

		[[nodiscard]] _MSTD_CONSTEXPR20 const_reverse_iterator rbegin() const { return _ordered_elements.crbegin(); }

		[[nodiscard]] _MSTD_CONSTEXPR20 const_reverse_iterator rend() const { return _ordered_elements.crend(); }

		[[nodiscard]] _MSTD_CONSTEXPR20 const_reverse_iterator crbegin() const { return _ordered_elements.crbegin(); }

		[[nodiscard]] _MSTD_CONSTEXPR20 const_reverse_iterator crend() const { return _ordered_elements.crend(); }

		/// @}

		/// @brief Checks if both sets have the same values in the same order.
		[[nodiscard]] _MSTD_CONSTEXPR20 bool operator==(const ordered_set& other) const {
			return _ordered_elements == other._ordered_elements;
		}

		/// @brief Negation of operator==.
		[[nodiscard]] _MSTD_CONSTEXPR20 bool operator!=(const ordered_set& other) const { return !(*this == other); }

#if _MSTD_HAS_CXX20
		/// @brief Lexicographical comparison of values in insertion order.
		[[nodiscard]] constexpr auto operator<=>(const ordered_set& other) const {
			return _ordered_elements <=> other._ordered_elements;
		}
#else
		/// @brief Lexicographical comparison of values in insertion order.
		/// @{
		[[nodiscard]] bool operator<(const ordered_set& other) const { return _ordered_elements < other._ordered_elements; }

		[[nodiscard]] bool operator<=(const ordered_set& other) const { return !(other < *this); }

		[[nodiscard]] bool operator>(const ordered_set& other) const { return other < *this; }

		[[nodiscard]] bool operator>=(const ordered_set& other) const { return !(*this < other); }

		/// @}
#endif

		/// @brief Value at the index (unchecked).
		/// @{
		[[nodiscard]] _MSTD_CONSTEXPR20 value_type& operator[](const size_type idx) { return _ordered_elements[idx]; }

		[[nodiscard]] _MSTD_CONSTEXPR20 const value_type& operator[](const size_type idx) const { return _ordered_elements[idx]; }

		/// @}
	};
} // namespace mstd

/// @}
#endif
