/*
 * mstd - Maipa's Standard Library
 *
 * Licensed under the BSD 3-Clause License with Attribution Requirement.
 * See the LICENSE file for details: https://github.com/MAIPA01/mstd/blob/main/LICENSE
 *
 * Copyright (c) 2025, Patryk Antosik (MAIPA01)
 */

#pragma once
#ifndef _MSTD_STABLE_VECTOR_HPP_
#define _MSTD_STABLE_VECTOR_HPP_

#include <mstd/config.hpp>

#include <mstd/assert.hpp>
#include <mstd/bool_vector.hpp>
#include <mstd/containers_types.hpp>

/**
 * @defgroup mstd_containers_stable_vector stable_vector
 * @ingroup mstd_containers
 * @brief Vector with stable ids (<mstd/stable_vector.hpp>).
 * @{
 */
namespace mstd {
	/**
	 * @brief Dense vector whose elements are accessed by ids that stay valid after erasing other elements.
	 *
	 * Values are stored contiguously, erasing moves the last value into the gap and frees its id for later inserts.
	 * @tparam T type of values
	 * @tparam Allocator allocator of values (rebound for the tables of ids)
	 */
	template<class T, class Allocator>
	class stable_vector {
	public:
		/// @brief Type of values.
		using value_type	  = remove_cvref_t<T>;
		/// @brief Allocator of values.
		using allocator_type  = Allocator;
		/// @brief Reference and pointer to a value.
		/// @{
		using reference		  = value_type&;
		using const_reference = const value_type&;
		using pointer		  = typename std::allocator_traits<allocator_type>::pointer;
		using const_pointer	  = typename std::allocator_traits<allocator_type>::const_pointer;
		/// @}

	private:
		/// @brief Storage of values.
		using _data_type = utils::vector_of<value_type, allocator_type>;

	public:
		/// @brief Size and difference types.
		/// @{
		using size_type				 = typename _data_type::size_type;
		using difference_type		 = typename _data_type::difference_type;
		/// @}
		/// @brief Iterators over values in storage order.
		/// @{
		using iterator				 = typename _data_type::iterator;
		using const_iterator		 = typename _data_type::const_iterator;
		using reverse_iterator		 = typename _data_type::reverse_iterator;
		using const_reverse_iterator = typename _data_type::const_reverse_iterator;
		/// @}

	private:
		/// @brief Allocator of the tables of ids.
		using _id_allocator_type = typename std::allocator_traits<allocator_type>::template rebind_alloc<size_type>;

		/// @brief Id to storage index and storage index to id tables.
		/// @{
		using _to_data_type		 = std::vector<size_type, _id_allocator_type>;
		using _to_id_type		 = std::vector<size_type, _id_allocator_type>;
		/// @}

		/// @brief Storage index of every id (>= active_slots() for free ids).
		_to_data_type _to_data;
		/// @brief Id of every storage slot.
		_to_id_type _to_id;
		/// @brief Values.
		_data_type _data;

		/// @brief Adds count new free ids.
		_MSTD_CONSTEXPR20 void _append_indexes(size_type count) {
			size_type new_size = _to_data.size() + count;

				// the capacity at least doubles (reserve() alone gives exactly the asked one), so push_back() is amortized O(1)
				if (new_size > _to_data.capacity()) {
					const size_type new_capacity = std::max(new_size, 2 * _to_data.capacity());
					_to_id.reserve(new_capacity);
					_to_data.reserve(new_capacity);
				}

				for (size_type i = _to_data.size(); i < new_size; ++i) {
					_to_data.push_back(i);
					_to_id.push_back(i);
				}
		}

		/// @brief Inserts the value on the first free id.
		template<class U>
		_MSTD_CONSTEXPR20 iterator _insert(U&& value) {
				if (_data.size() == size()) { _append_indexes(1); }
			return _data.insert(_data.cend(), std::forward<U>(value));
		}

		/// @brief Inserts the value at the id (replaces an existing value).
		template<class U>
		_MSTD_CONSTEXPR20 iterator _insert_at(const size_type id, U&& value) {
				if (has_value(id)) {
					value_type& current = _data[_to_data[id]];
						// a move of the value to itself would clear it
						if (std::addressof(current) != std::addressof(value)) { current = std::forward<U>(value); }
					return std::next(_data.begin(), _to_data[id]);
				}

				if (id >= size()) { _append_indexes(id + 1 - size()); }

			// the value is added at the first free position, the id takes it from the id which was there
			auto iter				 = _data.insert(_data.cend(), std::forward<U>(value));
			const size_type last	 = _data.size() - 1;
			const size_type position = _to_data[id];
				if (position != last) {
					const size_type other_id = _to_id[last];
					std::swap(_to_id[position], _to_id[last]);
					std::swap(_to_data[id], _to_data[other_id]);
				}
			return iter;
		}

		/// @brief Id of pos for insert_at(), the first free id for end().
		[[nodiscard]] _MSTD_CONSTEXPR20 size_type _insert_id(const_iterator pos) const {
			return pos == _data.cend() ? get_next_id() : get_id(pos);
		}

		/// @brief Inserts the value at the id of pos.
		template<class U>
		_MSTD_CONSTEXPR20 iterator _insert_at(const_iterator pos, U&& value) {
			return _insert_at(_insert_id(pos), std::forward<U>(value));
		}

		/// @brief Inserts the value on the first free id.
		template<class U>
		_MSTD_CONSTEXPR20 void _push_back(U&& value) {
			_insert(std::forward<U>(value));
		}

		/// @brief Erases values in the range.
		_MSTD_CONSTEXPR20 iterator _erase(const_iterator first, const_iterator last) {
			// erasing changes only the order of the values from first
			const auto position = std::distance(_data.cbegin(), first);
			const _to_id_type ids(std::next(_to_id.cbegin(), position),
			  std::next(_to_id.cbegin(), std::distance(_data.cbegin(), last)), _to_id.get_allocator());
				for (const size_type id : ids) { erase(id); }
			return std::next(_data.begin(), position);
		}

		/// @brief Erases ids >= count, every id < count has a value after resize.
		template<class... V>
		_MSTD_CONSTEXPR20 void _resize(const size_type count, const V&... value) {
				for (size_type id = size(); id > count; --id) {
						if (has_value(id - 1)) { erase(id - 1); }
				}
				if (count > size()) { _append_indexes(count - size()); }
			_data.resize(count, value...);
		}

		/// @brief Makes sure there are at least count free ids.
		_MSTD_CONSTEXPR20 void _reserve_free_slots(const size_type count) {
				if (count > empty_slots()) { _append_indexes(count - empty_slots()); }
		}

	public:
		/// @brief Empty vector.
		_MSTD_CONSTEXPR20 stable_vector()						  = default;

		/// @brief Copy and move constructors.
		/// @{
		_MSTD_CONSTEXPR20 stable_vector(const stable_vector&)	  = default;
		_MSTD_CONSTEXPR20 stable_vector(stable_vector&&) noexcept = default;
		/// @}

		/// @brief Empty vector using the allocator.
		_MSTD_CONSTEXPR20 explicit stable_vector(const allocator_type& alloc)
			: _to_data(_id_allocator_type(alloc)), _to_id(_id_allocator_type(alloc)), _data(alloc) {}

		/// @brief Copy and move constructors using the allocator.
		/// @{
		_MSTD_CONSTEXPR20 stable_vector(const stable_vector& other, const allocator_type& alloc)
			: _to_data(other._to_data, _id_allocator_type(alloc)), _to_id(other._to_id, _id_allocator_type(alloc)),
			  _data(other._data, alloc) {}

		_MSTD_CONSTEXPR20 stable_vector(stable_vector&& other, const allocator_type& alloc)
			: _to_data(std::move(other._to_data), _id_allocator_type(alloc)),
			  _to_id(std::move(other._to_id), _id_allocator_type(alloc)), _data(std::move(other._data), alloc) {}

		/// @}

		/// @brief Vector of count default values.
		_MSTD_CONSTEXPR20 explicit stable_vector(const size_type count, const allocator_type& alloc = allocator_type())
			: stable_vector(alloc) {
			resize(count);
		}

		/// @brief Vector of count copies of value.
		_MSTD_CONSTEXPR20 stable_vector(const size_type count, const value_type& value,
		  const allocator_type& alloc = allocator_type())
			: stable_vector(alloc) {
			resize(count, value);
		}

		/// @brief Vector of the values (ids 0, 1, ...).
		_MSTD_CONSTEXPR20 stable_vector(std::initializer_list<value_type> init, const allocator_type& alloc = allocator_type())
			: _to_data(_id_allocator_type(alloc)), _to_id(_id_allocator_type(alloc)), _data(init, alloc) {
			_append_indexes(_data.size());
		}

		/// @brief Vector of the values from the range (ids 0, 1, ...).
#if _MSTD_HAS_CXX20
		template<iterator_of<value_type> Iter>
#else
		template<class Iter, std::enable_if_t<is_iterator_of_v<Iter, value_type>, bool> = true>
#endif
		_MSTD_CONSTEXPR20 stable_vector(Iter begin, Iter end, const allocator_type& alloc = allocator_type())
			: _to_data(_id_allocator_type(alloc)), _to_id(_id_allocator_type(alloc)), _data(begin, end, alloc) {
			_append_indexes(_data.size());
		}

		/// @brief Destructor.
		_MSTD_CONSTEXPR20 ~stable_vector()									 = default;

		/// @brief Copy and move assignment.
		/// @{
		_MSTD_CONSTEXPR20 stable_vector& operator=(const stable_vector&)	 = default;
		_MSTD_CONSTEXPR20 stable_vector& operator=(stable_vector&&) noexcept = default;
		/// @}

#pragma region INSERT_ON_FREE_SPOT

		/// @brief Inserts the value on the first free id.
		/// @{
		_MSTD_CONSTEXPR20 iterator insert(const value_type& value) { return _insert<const value_type&>(value); }

		_MSTD_CONSTEXPR20 iterator insert(value_type&& value) { return _insert(std::move(value)); }

		/// @}

		/// @brief Inserts count copies of value on free ids.
		_MSTD_CONSTEXPR20 iterator insert(const value_type& value, const size_type count) {
			_reserve_free_slots(count);
			return _data.insert(_data.cend(), count, value);
		}

		/// @brief Inserts the values from the range on free ids.
#if _MSTD_HAS_CXX20
		template<iterator_of<value_type> Iter>
#else
		template<class Iter, std::enable_if_t<is_iterator_of_v<Iter, value_type>, bool> = true>
#endif
		_MSTD_CONSTEXPR20 iterator insert(Iter first, const Iter& last) {
				if constexpr (std::is_base_of_v<std::forward_iterator_tag,
								typename std::iterator_traits<Iter>::iterator_category>) {
					_reserve_free_slots(static_cast<size_type>(std::distance(first, last)));
					return _data.insert(_data.cend(), first, last);
				}
				else { // the range can be read only once
					const auto position = static_cast<difference_type>(_data.size());
						for (; first != last; ++first) { _insert(value_type(*first)); }
					return std::next(_data.begin(), position);
				}
		}

		/// @brief Inserts the values on free ids.
		_MSTD_CONSTEXPR20 iterator insert(std::initializer_list<value_type> init) { return insert(init.begin(), init.end()); }

#pragma endregion INSERT_ON_FREE_SPOT

#pragma region INSERT_AT_IDX

		/// @brief Inserts the value at the id (replaces an existing value).
		/// @{
		_MSTD_CONSTEXPR20 iterator insert_at(const size_type id, const value_type& value) { return _insert_at(id, value); }

		_MSTD_CONSTEXPR20 iterator insert_at(const size_type id, value_type&& value) { return _insert_at(id, std::move(value)); }

		/// @}

		/// @brief Inserts count copies of value at ids id, id + 1, ...
		_MSTD_CONSTEXPR20 iterator insert_at(const size_type id, const value_type& value, const size_type count) {
			// NOLINTNEXTLINE(performance-unnecessary-copy-initialization): value can be a reference to a value of this vector
			const value_type copy(value);
			iterator iter = end();
				for (size_type i = 0; i < count; ++i) { iter = _insert_at(id + i, copy); }
			return iter;
		}

		/// @brief Inserts the values from the range at ids id, id + 1, ...
#if _MSTD_HAS_CXX20
		template<iterator_of<value_type> Iter>
#else
		template<class Iter, std::enable_if_t<is_iterator_of_v<Iter, value_type>, bool> = true>
#endif
		_MSTD_CONSTEXPR20 iterator insert_at(size_type id, Iter first, Iter last) {
			iterator iter = end();
				for (Iter it = first; it != last; ++it, ++id) { iter = insert_at(id, *it); }
			return iter;
		}

		/// @brief Inserts the values at ids id, id + 1, ...
		_MSTD_CONSTEXPR20 iterator insert_at(const size_type id, std::initializer_list<value_type> init) {
			return insert_at(id, init.begin(), init.end());
		}

#pragma endregion INSERT_AT_IDX

#pragma region INSERT_AT_ITER

		/// @brief Inserts the value at the id of pos (replaces the value), at the first free id for end().
		/// @{
		_MSTD_CONSTEXPR20 iterator insert_at(const_iterator pos, const value_type& value) { return _insert_at(pos, value); }

		_MSTD_CONSTEXPR20 iterator insert_at(const_iterator pos, value_type&& value) { return _insert_at(pos, std::move(value)); }

		/// @}

		/// @brief Inserts count copies of value from the id of pos.
		_MSTD_CONSTEXPR20 iterator insert_at(const_iterator pos, const value_type& value, const size_type count) {
			return insert_at(_insert_id(pos), value, count);
		}

		/// @brief Inserts the values from the range from the id of pos.
#if _MSTD_HAS_CXX20
		template<iterator_of<value_type> Iter>
#else
		template<class Iter, std::enable_if_t<is_iterator_of_v<Iter, value_type>, bool> = true>
#endif
		_MSTD_CONSTEXPR20 iterator insert_at(const_iterator pos, Iter first, Iter last) {
			return insert_at(_insert_id(pos), first, last);
		}

		/// @brief Inserts the values from the id of pos.
		_MSTD_CONSTEXPR20 iterator insert_at(const_iterator pos, std::initializer_list<value_type> init) {
			return insert_at(pos, init.begin(), init.end());
		}

#pragma endregion INSERT_AT_ITER

#pragma region EMPLACE_ON_FREE_SPOT

		/// @brief Constructs a value on the first free id.
#if _MSTD_HAS_CXX20
		template<class... Args>
#else
		template<class... Args, std::enable_if_t<std::is_constructible_v<value_type, Args...>, bool> = true>
#endif
		_MSTD_CONSTEXPR20 iterator emplace(Args&&... args) _MSTD_REQUIRES((std::constructible_from<value_type, Args...>)) {
			return insert(value_type(std::forward<Args>(args)...));
		}

#pragma endregion

#pragma region EMPLACE_AT_IDX

		/// @brief Constructs a value at the id (replaces an existing value).
#if _MSTD_HAS_CXX20
		template<class... Args>
#else
		template<class... Args, std::enable_if_t<std::is_constructible_v<value_type, Args...>, bool> = true>
#endif
		_MSTD_CONSTEXPR20 iterator emplace_at(const size_type id,
		  Args&&... args) _MSTD_REQUIRES((std::constructible_from<value_type, Args...>)) {
			return insert_at(id, value_type(std::forward<Args>(args)...));
		}

#pragma endregion

#pragma region EMPLACE_AT_ITER

		/// @brief Constructs a value at the id of pos.
#if _MSTD_HAS_CXX20
		template<class... Args>
#else
		template<class... Args, std::enable_if_t<std::is_constructible_v<value_type, Args...>, bool> = true>
#endif
		_MSTD_CONSTEXPR20 iterator emplace_at(const_iterator pos,
		  Args&&... args) _MSTD_REQUIRES((std::constructible_from<value_type, Args...>)) {
			return insert_at(pos, value_type(std::forward<Args>(args)...));
		}

#pragma endregion

		/// @brief Constructs a value on the first free id.
#if _MSTD_HAS_CXX20
		template<class... Args>
#else
		template<class... Args, std::enable_if_t<std::is_constructible_v<value_type, Args...>, bool> = true>
#endif
		_MSTD_CONSTEXPR20 value_type& emplace_back(
		  Args&&... args
		) _MSTD_REQUIRES((std::constructible_from<value_type, Args...>)) {
			return *emplace(std::forward<Args>(args)...);
		}

		/// @brief Inserts the value on the first free id.
		/// @{
		_MSTD_CONSTEXPR20 void push_back(const value_type& value) { _push_back(value); }

		_MSTD_CONSTEXPR20 void push_back(value_type&& value) { _push_back(std::move(value)); }

		/// @}

		/**
		 * @brief Erases the value with the id, its id becomes free.
		 * @note Asserts that the id is in range
		 * @return iterator to the value moved into the gap, end() if it was the last value (in storage order) or the id has no
		 * value; it = v.erase(it) visits every value
		 */
		_MSTD_CONSTEXPR20 iterator erase(const size_type id) {
			mstd_assert(id < size(), "Index out of bounds");
				if (!has_value(id)) { return _data.end(); }

			// get data index
			size_type data_index	  = _to_data[id];
			size_type last_data_index = _data.size() - 1;

			// swap data (move current to back)
			std::swap(_data[data_index], _data[last_data_index]);

			// swap ids (move to same position as data)
			std::swap(_to_id[data_index], _to_id[last_data_index]);

			// erase last item in data
			_data.pop_back();

			// update indexes (update to data pointers)
			std::swap(_to_data[_to_id[data_index]], _to_data[id]);

				// shrink to_data and to_id to last possible id
				while (!_to_data.empty() && !has_value(_to_data.size() - 1)) {
					size_type last_id			= _to_data.size() - 1;

					size_type pos_in_to_id		= _to_data[last_id];
					size_type last_pos_in_to_id = _to_id.size() - 1;

						if (pos_in_to_id != last_pos_in_to_id) {
							size_type id_at_last_pos = _to_id[last_pos_in_to_id];

							std::swap(_to_id[pos_in_to_id], _to_id[last_pos_in_to_id]);
							std::swap(_to_data[last_id], _to_data[id_at_last_pos]);
						}

					_to_data.pop_back();
					_to_id.pop_back();
				}

			return std::next(_data.begin(), static_cast<difference_type>(data_index));
		}

		/// @brief Erases values with ids in [first_id, end_id), returns the result of the last erase(id).
		_MSTD_CONSTEXPR20 iterator erase(const size_type first_id, const size_type end_id) {
			iterator iter = end();
				for (size_type i = first_id; i < end_id && i < size(); ++i) { iter = erase(i); }
			return iter;
		}

		/// @brief Erases the value at pos.
		/// @{
		_MSTD_CONSTEXPR20 iterator erase(iterator pos) {
			mstd_assert(pos != _data.end(), "Pos out of bounds");
			return erase(get_id(pos));
		}

		_MSTD_CONSTEXPR20 iterator erase(const_iterator pos) {
			mstd_assert(pos != _data.cend(), "Pos out of bounds");
			return erase(get_id(pos));
		}

		/// @}

		/// @brief Erases values in the range, returns an iterator to the values moved into the gap.
		/// @{
		_MSTD_CONSTEXPR20 iterator erase(iterator first, iterator last) { return _erase(first, last); }

		_MSTD_CONSTEXPR20 iterator erase(const_iterator first, const_iterator last) { return _erase(first, last); }

		/// @}

		/// @brief Reserves memory for new_capacity values.
		_MSTD_CONSTEXPR20 void reserve(const size_type new_capacity) {
			_to_id.reserve(new_capacity);
			_to_data.reserve(new_capacity);
			_data.reserve(new_capacity);
		}

		/// @brief Erases ids >= count, every id < count has a value after resize.
		/// @{
		_MSTD_CONSTEXPR20 void resize(const size_type count) { _resize(count); }

		_MSTD_CONSTEXPR20 void resize(const size_type count, const value_type& value) { _resize(count, value_type(value)); }

		/// @}

		/// @brief Swaps contents with other.
		_MSTD_CONSTEXPR20 void swap(stable_vector& other) noexcept {
			_data.swap(other._data);
			_to_id.swap(other._to_id);
			_to_data.swap(other._to_data);
		}

		/// @brief Removes all values and ids.
		_MSTD_CONSTEXPR20 void clear() {
			_to_data.clear();
			_to_id.clear();
			_data.clear();
		}

		/// @brief First value in storage order.
		/// @{
		[[nodiscard]] _MSTD_CONSTEXPR20 value_type& front() { return _data.front(); }

		[[nodiscard]] _MSTD_CONSTEXPR20 const value_type& front() const { return _data.front(); }

		/// @}

		/// @brief Last value in storage order.
		/// @{
		[[nodiscard]] _MSTD_CONSTEXPR20 value_type& back() { return _data.back(); }

		[[nodiscard]] _MSTD_CONSTEXPR20 const value_type& back() const { return _data.back(); }

		/// @}

		/// @brief Iterator to the value with the id (asserts that it exists).
		/// @{
		[[nodiscard]] _MSTD_CONSTEXPR20 iterator get(const size_type id) {
			mstd_assert(id < size(), "Index out of bounds");
			mstd_assert(has_value(id), "Index is a pointer to empty element");

			return std::next(begin(), _to_data[id]);
		}

		[[nodiscard]] _MSTD_CONSTEXPR20 const_iterator get(const size_type id) const {
			mstd_assert(id < size(), "Index out of bounds");
			mstd_assert(has_value(id), "Index is a pointer to empty element");

			return std::next(cbegin(), _to_data[id]);
		}

		/// @}

		/// @brief Iterator to the value with the id or end().
		/// @{
		[[nodiscard]] _MSTD_CONSTEXPR20 iterator try_get(const size_type id) {
				if (has_value(id)) { return get(id); }
			return end();
		}

		[[nodiscard]] _MSTD_CONSTEXPR20 const_iterator try_get(const size_type id) const {
				if (has_value(id)) { return get(id); }
			return cend();
		}

		/// @}

		/// @brief Value with the id (asserts that it exists).
		/// @{
		[[nodiscard]] _MSTD_CONSTEXPR20 value_type& at(const size_type id) {
			mstd_assert(id < size(), "Index out of bounds");
			mstd_assert(has_value(id), "Index is a pointer to empty element");

			return _data[_to_data[id]];
		}

		[[nodiscard]] _MSTD_CONSTEXPR20 const value_type& at(const size_type id) const {
			mstd_assert(id < size(), "Index out of bounds");
			mstd_assert(has_value(id), "Index is a pointer to empty element");

			return _data[_to_data[id]];
		}

		/// @}

		/// @brief Pointer to the value with the id or nullptr.
		/// @{
		[[nodiscard]] _MSTD_CONSTEXPR20 value_type* try_at(const size_type id) {
				if (has_value(id)) { return &at(id); }
			return nullptr;
		}

		[[nodiscard]] _MSTD_CONSTEXPR20 const value_type* try_at(const size_type id) const {
				if (has_value(id)) { return &at(id); }
			return nullptr;
		}

		/// @}

		/// @brief Id of the first value in storage order.
		[[nodiscard]] _MSTD_CONSTEXPR20 size_type front_id() const { return get_id(0); }

		/// @brief Id of the last value in storage order.
		[[nodiscard]] _MSTD_CONSTEXPR20 size_type back_id() const { return get_id(active_slots() - 1); }

		/// @brief Id which the next insert() will use.
		[[nodiscard]] _MSTD_CONSTEXPR20 size_type get_next_id() const {
				if (empty_slots() != 0) { return get_id(active_slots()); }
			return size();
		}

		/// @brief Id of the value at the storage index or iterator.
		/// @{
		[[nodiscard]] _MSTD_CONSTEXPR20 size_type get_id(const size_type data_index) const {
			mstd_assert(data_index < size(), "Data index out of bounds");
			return _to_id[data_index];
		}

		[[nodiscard]] _MSTD_CONSTEXPR20 size_type get_id(iterator pos) {
			mstd_assert(pos != _data.end(), "Pos out of bounds");
			return get_id(std::distance(_data.begin(), pos));
		}

		[[nodiscard]] _MSTD_CONSTEXPR20 size_type get_id(const_iterator pos) const {
			mstd_assert(pos != _data.cend(), "Pos out of bounds");
			return get_id(std::distance(_data.cbegin(), pos));
		}

		/// @}

		/// @brief Number of values.
		[[nodiscard]] _MSTD_CONSTEXPR20 size_type active_slots() const { return _data.size(); }

		/// @brief Number of free ids.
		[[nodiscard]] _MSTD_CONSTEXPR20 size_type empty_slots() const { return size() - active_slots(); }

		/// @brief Number of ids (values and free ids).
		[[nodiscard]] _MSTD_CONSTEXPR20 size_type size() const { return _to_data.size(); }

		/// @brief Number of ids that fit without reallocation.
		[[nodiscard]] _MSTD_CONSTEXPR20 size_type capacity() const { return _to_data.capacity(); }

		/// @brief Maximum number of values.
		[[nodiscard]] _MSTD_CONSTEXPR20 size_type max_size() const { return _data.max_size(); }

		/// @brief Checks if there are no values.
		[[nodiscard]] _MSTD_CONSTEXPR20 bool empty() const { return _data.empty(); }

		/// @brief Checks if the id (or the id of the iterator) has a value.
		/// @{
		[[nodiscard]] _MSTD_CONSTEXPR20 bool has_value(const size_type id) const {
			return id < size() && _to_data[id] < _data.size();
		}

		[[nodiscard]] _MSTD_CONSTEXPR20 bool has_value(iterator pos) const { return has_value(get_id(pos)); }

		[[nodiscard]] _MSTD_CONSTEXPR20 bool has_value(const_iterator pos) const { return has_value(get_id(pos)); }

		/// @}

		/// @brief Iterators over values in storage order.
		/// @{
		[[nodiscard]] _MSTD_CONSTEXPR20 iterator begin() { return _data.begin(); }

		[[nodiscard]] _MSTD_CONSTEXPR20 const_iterator begin() const { return _data.begin(); }

		[[nodiscard]] _MSTD_CONSTEXPR20 const_iterator cbegin() const { return _data.cbegin(); }

		[[nodiscard]] _MSTD_CONSTEXPR20 iterator end() { return _data.end(); }

		[[nodiscard]] _MSTD_CONSTEXPR20 const_iterator end() const { return _data.end(); }

		[[nodiscard]] _MSTD_CONSTEXPR20 const_iterator cend() const { return _data.cend(); }

		[[nodiscard]] _MSTD_CONSTEXPR20 reverse_iterator rbegin() { return _data.rbegin(); }

		[[nodiscard]] _MSTD_CONSTEXPR20 const_reverse_iterator rbegin() const { return _data.rbegin(); }

		[[nodiscard]] _MSTD_CONSTEXPR20 reverse_iterator rend() { return _data.rend(); }

		[[nodiscard]] _MSTD_CONSTEXPR20 const_reverse_iterator rend() const { return _data.rend(); }

		[[nodiscard]] _MSTD_CONSTEXPR20 const_reverse_iterator crbegin() const { return _data.crbegin(); }

		[[nodiscard]] _MSTD_CONSTEXPR20 const_reverse_iterator crend() const { return _data.crend(); }

		/// @}

		/// @brief Value with the id (asserts that it exists).
		/// @{
		[[nodiscard]] _MSTD_CONSTEXPR20 value_type& operator[](const size_type id) { return at(id); }

		[[nodiscard]] _MSTD_CONSTEXPR20 const value_type& operator[](const size_type id) const { return at(id); }

		/// @}

		/// @brief Allocator of values.
		[[nodiscard]] _MSTD_CONSTEXPR20 allocator_type get_allocator() const noexcept { return _data.get_allocator(); }

		/// @brief Pointer to values in storage order.
		/// @{
		[[nodiscard]] value_type* data() { return _data.data(); }

		[[nodiscard]] const value_type* data() const { return _data.data(); }

		/// @}

		/// @brief Checks if both vectors have the same values, ids and order of free ids (the next inserts get the same ids).
		[[nodiscard]] _MSTD_CONSTEXPR20 bool operator==(const stable_vector& other) const {
			return _data == other._data && _to_id == other._to_id; // _to_data is the inverse of _to_id
		}

		/// @brief Negation of operator==.
		[[nodiscard]] _MSTD_CONSTEXPR20 bool operator!=(const stable_vector& other) const { return !(*this == other); }

#if _MSTD_HAS_CXX20
		/// @brief Lexicographical comparison of values, then ids (also the order of free ids).
		[[nodiscard]] constexpr auto operator<=>(const stable_vector& other) const {
			// values can have a weaker ordering than ids (std::partial_ordering of double)
			using category = std::common_comparison_category_t<decltype(_data <=> other._data), std::strong_ordering>;
				if (const category cmp = _data <=> other._data; cmp != 0) { return cmp; }

			return category(_to_id <=> other._to_id); // _to_data is the inverse of _to_id
		}
#else
		/// @brief Lexicographical comparison of values, then ids (also the order of free ids).
		/// @{
		[[nodiscard]] bool operator<(const stable_vector& other) const {
				if (_data < other._data) { return true; }
				if (other._data < _data) { return false; }

			return _to_id < other._to_id; // _to_data is the inverse of _to_id
		}

		[[nodiscard]] bool operator<=(const stable_vector& other) const { return !(other < *this); }

		[[nodiscard]] bool operator>(const stable_vector& other) const { return other < *this; }

		[[nodiscard]] bool operator>=(const stable_vector& other) const { return !(*this < other); }

		/// @}
#endif
	};
} // namespace mstd

/// @}

#endif
