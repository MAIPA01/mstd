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
		using _data_type = std::vector<value_type, allocator_type>;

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
		_to_data_type _toData;
		/// @brief Id of every storage slot.
		_to_id_type _toId;
		/// @brief Values.
		_data_type _data;

		/// @brief Adds count new free ids.
		_MSTD_CONSTEXPR20 void _append_indexes(size_type count) {
			size_type newSize = _toData.size() + count;

			_toId.reserve(newSize);
			_toData.reserve(newSize);

				for (size_type i = _toData.size(); i < newSize; ++i) {
					_toData.push_back(i);
					_toId.push_back(i);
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
					_data[_toData[id]] = std::forward<U>(value);
					return std::next(_data.begin(), _toData[id]);
				}

				if (id >= size()) { _append_indexes(id + 1 - size()); }

			// the value is added at the first free position, the id takes it from the id which was there
			auto iter				 = _data.insert(_data.cend(), std::forward<U>(value));
			const size_type last	 = _data.size() - 1;
			const size_type position = _toData[id];
				if (position != last) {
					const size_type otherId = _toId[last];
					std::swap(_toId[position], _toId[last]);
					std::swap(_toData[id], _toData[otherId]);
				}
			return iter;
		}

		/// @brief Inserts the value at the id of pos.
		template<class U>
		_MSTD_CONSTEXPR20 iterator _insert_at(const_iterator pos, U&& value) {
			return _insert_at(_toId[std::distance(_data.cbegin(), pos)], std::forward<U>(value));
		}

		/// @brief Inserts the value on the first free id.
		template<class U>
		_MSTD_CONSTEXPR20 void _push_back(U&& value) {
			_insert(std::forward<U>(value));
		}

		/// @brief Erases values with the given ids.
		_MSTD_CONSTEXPR20 iterator _erase(const _to_id_type& indexes) {
			auto iter = end();
				for (const auto& idx : indexes) { iter = erase(idx); }
			return iter;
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
			: _toData(_id_allocator_type(alloc)), _toId(_id_allocator_type(alloc)), _data(alloc) {}

		/// @brief Copy and move constructors using the allocator.
		/// @{
		_MSTD_CONSTEXPR20 stable_vector(const stable_vector& other, const allocator_type& alloc)
			: _toData(other._toData, _id_allocator_type(alloc)), _toId(other._toId, _id_allocator_type(alloc)),
			  _data(other._data, alloc) {}

		_MSTD_CONSTEXPR20 stable_vector(stable_vector&& other, const allocator_type& alloc)
			: _toData(std::move(other._toData), _id_allocator_type(alloc)),
			  _toId(std::move(other._toId), _id_allocator_type(alloc)), _data(std::move(other._data), alloc) {}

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
			: _toData(_id_allocator_type(alloc)), _toId(_id_allocator_type(alloc)), _data(init, alloc) {
			_append_indexes(_data.size());
		}

		/// @brief Vector of the values from the range (ids 0, 1, ...).
	#if _MSTD_HAS_CXX20
		template<iterator_of<value_type> Iter>
	#else
		template<class Iter, std::enable_if_t<is_iterator_of_v<Iter, value_type>, bool> = true>
	#endif
		_MSTD_CONSTEXPR20 stable_vector(Iter begin, Iter end, const allocator_type& alloc = allocator_type())
			: _toData(_id_allocator_type(alloc)), _toId(_id_allocator_type(alloc)), _data(begin, end, alloc) {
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
		_MSTD_CONSTEXPR20 iterator insert(Iter first, Iter last) {
			_reserve_free_slots(static_cast<size_type>(std::distance(first, last)));
			return _data.insert(_data.cend(), first, last);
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
			iterator iter = end();
				for (size_type i = 0; i < count; ++i) { iter = _insert_at(id + i, value); }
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

		/// @brief Inserts the value at the id of pos (replaces the value).
		/// @{
		_MSTD_CONSTEXPR20 iterator insert_at(const_iterator pos, const value_type& value) { return _insert_at(pos, value); }

		_MSTD_CONSTEXPR20 iterator insert_at(const_iterator pos, value_type&& value) { return _insert_at(pos, std::move(value)); }

		/// @}

		/// @brief Inserts count copies of value from the id of pos.
		_MSTD_CONSTEXPR20 iterator insert_at(const_iterator pos, const value_type& value, const size_type count) {
			return insert_at(get_id(pos), value, count);
		}

		/// @brief Inserts the values from the range from the id of pos.
	#if _MSTD_HAS_CXX20
		template<iterator_of<value_type> Iter>
	#else
		template<class Iter, std::enable_if_t<is_iterator_of_v<Iter, value_type>, bool> = true>
	#endif
		_MSTD_CONSTEXPR20 iterator insert_at(const_iterator pos, Iter first, Iter last) {
			return insert_at(_toId[std::distance(_data.cbegin(), pos)], first, last);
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
		 * @return iterator to the value moved into the gap
		 */
		_MSTD_CONSTEXPR20 iterator erase(const size_type id) {
			mstd_assert(id < size(), "Index out of bounds");
				if (!has_value(id)) { return _data.end(); }

			// get data index
			size_type dataIndex		= _toData[id];
			size_type lastDataIndex = _data.size() - 1;

			// swap data (move current to back)
			std::swap(_data[dataIndex], _data[lastDataIndex]);

			// swap ids (move to same position as data)
			std::swap(_toId[dataIndex], _toId[lastDataIndex]);

			// erase last item in data
			_data.pop_back();

			// update indexes (update to data pointers)
			std::swap(_toData[_toId[dataIndex]], _toData[id]);

				// // if last id was not freed then we don't need to shrink toData and toId
				// if (id != _toData.size() - 1) { return end(); }

				// shrink toData and toId to last possible id
				while (!_toData.empty() && !has_value(_toData.size() - 1)) {
					size_type lastId		= _toData.size() - 1;

					size_type posInToId		= _toData[lastId];
					size_type lastPosInToId = _toId.size() - 1;

						if (posInToId != lastPosInToId) {
							size_type idAtLastPos = _toId[lastPosInToId];

							std::swap(_toId[posInToId], _toId[lastPosInToId]);
							std::swap(_toData[lastId], _toData[idAtLastPos]);
						}

					_toData.pop_back();
					_toId.pop_back();
				}

			return end();
		}

		/// @brief Erases values with ids in [firstId, endId).
		_MSTD_CONSTEXPR20 iterator erase(const size_type firstId, const size_type endId) {
			iterator iter = end();
				for (size_type i = firstId; i < endId; ++i) { iter = erase(i); }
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

		/// @brief Erases values in the range.
		/// @{
		_MSTD_CONSTEXPR20 iterator erase(iterator first, iterator last) {
			_to_id_type idsToErase(_toId.get_allocator());
			idsToErase.reserve(std::distance(first, last));

				for (auto it = first; it != last; ++it) { idsToErase.push_back(get_id(it)); }

			return _erase(idsToErase);
		}

		_MSTD_CONSTEXPR20 iterator erase(const_iterator first, const_iterator last) {
			_to_id_type idsToErase(_toId.get_allocator());
			idsToErase.reserve(std::distance(first, last));

				for (const_iterator it = first; it != last; ++it) { idsToErase.push_back(get_id(it)); }

			return _erase(idsToErase);
		}

		/// @}

		/// @brief Reserves memory for newCapacity values.
		_MSTD_CONSTEXPR20 void reserve(const size_type newCapacity) {
			_toData.reserve(newCapacity);
			_toId.reserve(newCapacity);
			_data.reserve(newCapacity);
		}

		/// @brief Erases ids >= count, every id < count has a value after resize.
		/// @{
		_MSTD_CONSTEXPR20 void resize(const size_type count) { _resize(count); }

		_MSTD_CONSTEXPR20 void resize(const size_type count, const value_type& value) { _resize(count, value); }

		/// @}

		/// @brief Swaps contents with other.
		_MSTD_CONSTEXPR20 void swap(stable_vector& other) noexcept {
			_data.swap(other._data);
			_toId.swap(other._toId);
			_toData.swap(other._toData);
		}

		/// @brief Removes all values and ids.
		_MSTD_CONSTEXPR20 void clear() {
			_toData.clear();
			_toId.clear();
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

			return std::next(begin(), _toData[id]);
		}

		[[nodiscard]] _MSTD_CONSTEXPR20 const_iterator get(const size_type id) const {
			mstd_assert(id < size(), "Index out of bounds");
			mstd_assert(has_value(id), "Index is a pointer to empty element");

			return std::next(cbegin(), _toData[id]);
		}

		/// @}

		/// @brief Iterator to the value with the id or end().
		/// @{
		[[nodiscard]] _MSTD_CONSTEXPR20 iterator try_get(const size_type id) {
			mstd_assert(id < size(), "Index out of bounds");
				if (has_value(id)) { return get(id); }
			return end();
		}

		[[nodiscard]] _MSTD_CONSTEXPR20 const_iterator try_get(const size_type id) const {
			mstd_assert(id < size(), "Index out of bounds");
				if (has_value(id)) { return get(id); }
			return cend();
		}

		/// @}

		/// @brief Value with the id (asserts that it exists).
		/// @{
		[[nodiscard]] _MSTD_CONSTEXPR20 value_type& at(const size_type id) {
			mstd_assert(id < size(), "Index out of bounds");
			mstd_assert(has_value(id), "Index is a pointer to empty element");

			return _data[_toData[id]];
		}

		[[nodiscard]] _MSTD_CONSTEXPR20 const value_type& at(const size_type id) const {
			mstd_assert(id < size(), "Index out of bounds");
			mstd_assert(has_value(id), "Index is a pointer to empty element");

			return _data[_toData[id]];
		}

		/// @}

		/// @brief Pointer to the value with the id or nullptr.
		/// @{
		[[nodiscard]] _MSTD_CONSTEXPR20 value_type* try_at(const size_type id) {
			mstd_assert(id < size(), "Index out of bounds");
				if (has_value(id)) { return &at(id); }
			return nullptr;
		}

		[[nodiscard]] _MSTD_CONSTEXPR20 const value_type* try_at(const size_type id) const {
			mstd_assert(id < size(), "Index out of bounds");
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
		[[nodiscard]] _MSTD_CONSTEXPR20 size_type get_id(const size_type dataIndex) const {
			mstd_assert(dataIndex < size(), "Data index out of bounds");
			return _toId[dataIndex];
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
		[[nodiscard]] _MSTD_CONSTEXPR20 size_type size() const { return _toData.size(); }

		/// @brief Number of ids that fit without reallocation.
		[[nodiscard]] _MSTD_CONSTEXPR20 size_type capacity() const { return _toData.capacity(); }

		/// @brief Maximum number of values.
		[[nodiscard]] _MSTD_CONSTEXPR20 size_type max_size() const { return _data.max_size(); }

		/// @brief Checks if there are no values.
		[[nodiscard]] _MSTD_CONSTEXPR20 bool empty() const { return _data.empty(); }

		/// @brief Checks if the id (or the id of the iterator) has a value.
		/// @{
		[[nodiscard]] _MSTD_CONSTEXPR20 bool has_value(const size_type id) const {
			return id < size() && _toData[id] < _data.size();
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

		/// @brief Checks if both vectors have the same values and ids.
		[[nodiscard]] _MSTD_CONSTEXPR20 bool operator==(const stable_vector& other) const {
			return _data == other._data && _toId == other._toId && _toData == other._toData;
		}

		/// @brief Negation of operator==.
		[[nodiscard]] _MSTD_CONSTEXPR20 bool operator!=(const stable_vector& other) const { return !(*this == other); }

	#if _MSTD_HAS_CXX20
		/// @brief Lexicographical comparison of values, then ids.
		[[nodiscard]] constexpr auto operator<=>(const stable_vector& other) const {
				if (auto cmp = _data <=> other._data; cmp != 0) { return cmp; }

				if (auto cmp = _toId <=> other._toId; cmp != 0) { return cmp; }

			return _toData <=> other._toData;
		}
	#else
		/// @brief Lexicographical comparison of values, then ids.
		/// @{
		[[nodiscard]] bool operator<(const stable_vector& other) const {
				if (_data < other._data) { return true; }
				if (other._data < _data) { return false; }

				if (_toId < other._toId) { return true; }
				if (other._toId < _toId) { return false; }

			return _toData < other._toData;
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