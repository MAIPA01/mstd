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
	 */
	template<class T>
	class ordered_set {
	public:
		/// @brief Type of values.
		using value_type			 = remove_cvref_t<T>;
		/// @brief Iterators over values in insertion order.
		/// @{
		using iterator				 = typename std::vector<value_type>::iterator;
		using const_iterator		 = typename std::vector<value_type>::const_iterator;
		using reverse_iterator		 = typename std::vector<value_type>::reverse_iterator;
		using const_reverse_iterator = typename std::vector<value_type>::const_reverse_iterator;
		/// @}

	private:
		/// @brief Values in insertion order.
		std::vector<value_type> _orderedElements;
		/// @brief Index of every value.
		std::unordered_map<value_type, size_t> _elementsMap;

		/// @brief Recalculates indexes of values from the given position.
		_MSTD_CONSTEXPR20 void _update_indexes(const size_t from) {
			static_assert(std::is_copy_constructible_v<value_type>, "Is not copy constructible");
				for (size_t i = from; i != _orderedElements.size(); ++i) { _elementsMap[_orderedElements[i]] = i; }
		}

		/// @brief Inserts the value before where, an existing value is moved there.
		template<class U>
		_MSTD_CONSTEXPR20 value_type& _insert(const_iterator where, U&& item) {
			const auto whereOffset = static_cast<size_t>(std::distance(_orderedElements.cbegin(), where));
			const auto it		   = _elementsMap.find(item);
				if (it == _elementsMap.end()) {
					_orderedElements.insert(where, std::forward<U>(item));
					_update_indexes(whereOffset);
					return _orderedElements[whereOffset];
				}

			// existing value is moved to where (no reallocation, item can be a reference to an element)
			const size_t from = it->second, to = std::min(whereOffset, _orderedElements.size() - 1);
			utils::move_element(_orderedElements.begin(), from, to);
			_update_indexes(std::min(from, to));
			return _orderedElements[to];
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

		/// @brief Set of the values in the given order (duplicates are skipped).
		_MSTD_CONSTEXPR20 ordered_set(std::initializer_list<value_type> init) { insert_back(init.begin(), init.end()); }

		/// @brief Set of the values from the range (duplicates are skipped).
	#if _MSTD_HAS_CXX20
		template<iterator_of<value_type> Iter>
	#else
		template<class Iter, std::enable_if_t<is_iterator_of_v<Iter, value_type>, bool> = true>
	#endif
		_MSTD_CONSTEXPR20 ordered_set(Iter begin, Iter end) {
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
			size_t currWhereOffset = std::distance(_orderedElements.cbegin(), where);
				for (Iter iter = begin; iter != end; ++iter, ++currWhereOffset) {
					currWhereOffset = std::clamp<size_t>(currWhereOffset, 0, _orderedElements.size());
					insert(std::next(_orderedElements.begin(), currWhereOffset), *iter);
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

		/// @brief Removes the value if present.
		_MSTD_CONSTEXPR20 void erase(const value_type& item) {
			const auto it = _elementsMap.find(item);
				if (it == _elementsMap.end()) { return; }
			const size_t elementOffset = it->second;
			_elementsMap.erase(it); // before the vector, item can be a reference to its element
			_orderedElements.erase(std::next(_orderedElements.begin(), elementOffset));
			_update_indexes(elementOffset);
		}

		/// @brief Checks if the value is in the set.
		[[nodiscard]] _MSTD_CONSTEXPR20 bool contains(const value_type& item) const { return find(item) != cend(); }

		/// @brief Iterator to the value or end().
		/// @{
		[[nodiscard]] _MSTD_CONSTEXPR20 iterator find(const value_type& item) {
			const auto it = _elementsMap.find(item);
			return it != _elementsMap.end() ? std::next(_orderedElements.begin(), it->second) : _orderedElements.end();
		}

		[[nodiscard]] _MSTD_CONSTEXPR20 const_iterator find(const value_type& item) const {
			const auto it = _elementsMap.find(item);
			return it != _elementsMap.end() ? std::next(_orderedElements.cbegin(), it->second) : _orderedElements.cend();
		}

		/// @}

		/// @brief Number of values.
		[[nodiscard]] _MSTD_CONSTEXPR20 size_t size() const { return _orderedElements.size(); }

		/// @brief Checks if the set is empty.
		[[nodiscard]] _MSTD_CONSTEXPR20 bool empty() const { return _orderedElements.empty(); }

		/// @brief Removes all values.
		_MSTD_CONSTEXPR20 void clear() {
			_orderedElements.clear();
			_elementsMap.clear();
		}

		/// @brief First value.
		/// @{
		[[nodiscard]] _MSTD_CONSTEXPR20 value_type& front() { return _orderedElements.front(); }

		[[nodiscard]] _MSTD_CONSTEXPR20 const value_type& front() const { return _orderedElements.front(); }

		/// @}

		/// @brief Last value.
		/// @{
		[[nodiscard]] _MSTD_CONSTEXPR20 value_type& back() { return _orderedElements.back(); }

		[[nodiscard]] _MSTD_CONSTEXPR20 const value_type& back() const { return _orderedElements.back(); }

		/// @}

		/// @brief Value at the index (bounds checked).
		/// @{
		[[nodiscard]] _MSTD_CONSTEXPR20 value_type& at(const size_t idx) { return _orderedElements.at(idx); }

		[[nodiscard]] _MSTD_CONSTEXPR20 const value_type& at(const size_t idx) const { return _orderedElements.at(idx); }

		/// @}

		/// @brief Iterators over values in insertion order.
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

		/// @brief Checks if both sets have the same values in the same order.
		[[nodiscard]] _MSTD_CONSTEXPR20 bool operator==(const ordered_set& other) const {
			return _orderedElements == other._orderedElements;
		}

		/// @brief Negation of operator==.
		[[nodiscard]] _MSTD_CONSTEXPR20 bool operator!=(const ordered_set& other) const { return !(*this == other); }

		/// @brief Value at the index (unchecked).
		/// @{
		[[nodiscard]] _MSTD_CONSTEXPR20 value_type& operator[](const size_t idx) { return _orderedElements[idx]; }

		[[nodiscard]] _MSTD_CONSTEXPR20 const value_type& operator[](const size_t idx) const { return _orderedElements[idx]; }

		/// @}
	};
} // namespace mstd

/// @}
#endif