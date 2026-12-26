/*
 * mstd - Maipa's Standard Library
 *
 * Licensed under the BSD 3-Clause License with Attribution Requirement.
 * See the LICENSE file for details: https://github.com/MAIPA01/mstd/blob/main/LICENSE
 *
 * Copyright (c) 2025, Patryk Antosik (MAIPA01)
 */

#pragma once
#ifndef _MSTD_BOOL_VECTOR_HPP_
#define _MSTD_BOOL_VECTOR_HPP_

#include <mstd/config.hpp>

#include <mstd/containers_utils.hpp>

/// @addtogroup mstd_containers_utils
/// @{
namespace mstd::utils {
	/// @brief Value of bool_vector.
	struct bool_element {
		/// @brief The value.
		bool value						  = false;

		/// @brief False.
		constexpr bool_element() noexcept = default;

		/// @brief The given value.
		constexpr bool_element(const bool element) noexcept : value(element) {}

		/// @brief The value.
		[[nodiscard]] constexpr operator bool() const noexcept { return value; }
	};

	/// @brief Random access iterator of bool_vector.
	/// @tparam Bool bool or const bool
	template<class Bool>
	class bool_iterator {
		/// @brief Element of the vector (const for const bool).
		using _element = std::conditional_t<std::is_const_v<Bool>, const bool_element, bool_element>;

		/// @brief Current element.
		_element* _ptr = nullptr;

		/// @brief Iterator at the element.
		explicit constexpr bool_iterator(_element* const ptr) noexcept : _ptr(ptr) {}

		template<class>
		friend class bool_iterator;
		template<class>
		friend class bool_vector;

	public:
		/// @brief Types of std::iterator_traits.
		/// @{
		using iterator_category = std::random_access_iterator_tag;
#if _MSTD_HAS_CXX20
		using iterator_concept = std::contiguous_iterator_tag;
#endif
		using value_type				   = bool;
		using difference_type			   = std::ptrdiff_t;
		using pointer					   = Bool*;
		using reference					   = Bool&;
		/// @}

		/// @brief Iterator without an element.
		constexpr bool_iterator() noexcept = default;

		/// @brief Read-only iterator from an iterator.
		template<class OBool, std::enable_if_t<std::is_const_v<Bool> && !std::is_const_v<OBool>, bool> = true>
		constexpr bool_iterator(const bool_iterator<OBool>& other) noexcept : _ptr(other._ptr) {}

		/// @brief Current value.
		[[nodiscard]] constexpr reference operator*() const noexcept { return _ptr->value; }

		/// @brief Pointer to the current value (std::to_address uses it also for begin() of an empty vector).
		[[nodiscard]] constexpr pointer operator->() const noexcept { return _ptr == nullptr ? nullptr : &_ptr->value; }

		/// @brief Value at the distance.
		[[nodiscard]] constexpr reference operator[](const difference_type distance) const noexcept {
			return _ptr[distance].value;
		}

		/// @brief Moves the iterator.
		/// @{
		constexpr bool_iterator& operator+=(const difference_type distance) noexcept {
			_ptr += distance;
			return *this;
		}

		constexpr bool_iterator& operator-=(const difference_type distance) noexcept { return *this += -distance; }

		constexpr bool_iterator& operator++() noexcept { return *this += 1; }

		constexpr bool_iterator& operator--() noexcept { return *this -= 1; }

		constexpr bool_iterator operator++(int) noexcept { return ++*this - 1; }

		constexpr bool_iterator operator--(int) noexcept { return --*this + 1; }

		/// @}

		/// @brief Moved iterator.
		/// @{
		[[nodiscard]] friend constexpr bool_iterator operator+(bool_iterator iter, const difference_type distance) noexcept {
			return iter += distance;
		}

		[[nodiscard]] friend constexpr bool_iterator operator+(const difference_type distance, bool_iterator iter) noexcept {
			return iter += distance;
		}

		[[nodiscard]] friend constexpr bool_iterator operator-(bool_iterator iter, const difference_type distance) noexcept {
			return iter -= distance;
		}

		/// @}

		/// @brief Distance between iterators.
		[[nodiscard]] friend constexpr difference_type operator-(const bool_iterator a, const bool_iterator b) noexcept {
			return a._ptr - b._ptr;
		}

		/// @brief Comparison of positions.
		/// @{
		[[nodiscard]] friend constexpr bool operator==(const bool_iterator a, const bool_iterator b) noexcept {
			return a._ptr == b._ptr;
		}

		[[nodiscard]] friend constexpr bool operator!=(const bool_iterator a, const bool_iterator b) noexcept {
			return a._ptr != b._ptr;
		}

		[[nodiscard]] friend constexpr bool operator<(const bool_iterator a, const bool_iterator b) noexcept {
			return a._ptr < b._ptr;
		}

		[[nodiscard]] friend constexpr bool operator>(const bool_iterator a, const bool_iterator b) noexcept {
			return a._ptr > b._ptr;
		}

		[[nodiscard]] friend constexpr bool operator<=(const bool_iterator a, const bool_iterator b) noexcept {
			return a._ptr <= b._ptr;
		}

		[[nodiscard]] friend constexpr bool operator>=(const bool_iterator a, const bool_iterator b) noexcept {
			return a._ptr >= b._ptr;
		}

		/// @}
	};

	/**
	 * @brief std::vector of bool with the interface of the vectors of other types: every value is a bool, so there are
	 * bool& and bool* (std::vector<bool> packs 8 values in a byte).
	 * @tparam Allocator allocator of bool (rebound for the elements)
	 */
	template<class Allocator>
	class bool_vector
		: private std::vector<bool_element, typename std::allocator_traits<Allocator>::template rebind_alloc<bool_element>> {
		/// @brief The vector of elements.
		using _base = std::vector<bool_element, typename std::allocator_traits<Allocator>::template rebind_alloc<bool_element>>;

		static_assert(sizeof(bool_element) == sizeof(bool));

		/// @brief Iterator of the base at pos.
		template<class Bool>
		[[nodiscard]] _MSTD_CONSTEXPR20 typename _base::const_iterator _base_pos(const bool_iterator<Bool> pos) const noexcept {
			return std::next(_base::cbegin(), pos._ptr - _base::data());
		}

		/// @brief Iterator at pos of the base.
		[[nodiscard]] _MSTD_CONSTEXPR20 bool_iterator<bool> _from_base(const typename _base::iterator pos) noexcept {
			return std::next(begin(), std::distance(_base::begin(), pos));
		}

	public:
		/// @brief Types of std::vector.
		/// @{
		using value_type				= bool;
		using allocator_type			= Allocator;
		using size_type					= typename _base::size_type;
		using difference_type			= std::ptrdiff_t;
		using iterator					= bool_iterator<bool>;
		using const_iterator			= bool_iterator<const bool>;
		using reverse_iterator			= std::reverse_iterator<iterator>;
		using const_reverse_iterator	= std::reverse_iterator<const_iterator>;
		/// @}

		/// @brief Constructors of std::vector.
		/// @{
		_MSTD_CONSTEXPR20 bool_vector() = default;

		_MSTD_CONSTEXPR20 explicit bool_vector(const allocator_type& alloc) noexcept
			: _base(typename _base::allocator_type(alloc)) {}

		_MSTD_CONSTEXPR20 bool_vector(const bool_vector& other, const allocator_type& alloc)
			: _base(other, typename _base::allocator_type(alloc)) {}

		_MSTD_CONSTEXPR20 bool_vector(bool_vector&& other, const allocator_type& alloc)
			: _base(std::move(other), typename _base::allocator_type(alloc)) {}

		template<class Iter>
		_MSTD_CONSTEXPR20 bool_vector(Iter first, Iter last, const allocator_type& alloc)
			: _base(first, last, typename _base::allocator_type(alloc)) {}

		_MSTD_CONSTEXPR20 bool_vector(const std::initializer_list<bool> init, const allocator_type& alloc)
			: bool_vector(init.begin(), init.end(), alloc) {}

		/// @}

		/// @brief Functions without values.
		/// @{
		using _base::capacity;
		using _base::clear;
		using _base::empty;
		using _base::max_size;
		using _base::pop_back;
		using _base::reserve;
		using _base::size;
		/// @}

		/// @brief Changes the number of values.
		_MSTD_CONSTEXPR20 void resize(const size_type count, const bool value = false) { _base::resize(count, value); }

		/// @brief Adds a value at the end.
		/// @{
		_MSTD_CONSTEXPR20 void push_back(const bool value) { _base::push_back(value); }

		template<class... Args>
		_MSTD_CONSTEXPR20 bool& emplace_back(Args&&... args) {
			return _base::emplace_back(bool(std::forward<Args>(args)...)).value;
		}

		/// @}

		/// @brief Inserts values before pos.
		/// @{
		_MSTD_CONSTEXPR20 iterator insert(const const_iterator pos, const bool value) {
			return _from_base(_base::insert(_base_pos(pos), value));
		}

		_MSTD_CONSTEXPR20 iterator insert(const const_iterator pos, const size_type count, const bool value) {
			return _from_base(_base::insert(_base_pos(pos), count, value));
		}

		template<class Iter>
		_MSTD_CONSTEXPR20 iterator insert(const const_iterator pos, Iter first, Iter last) {
			// std::vector can assign the values, the ones of std::vector<bool> are only convertible to bool
			const _base values(first, last, _base::get_allocator());
			return _from_base(_base::insert(_base_pos(pos), values.begin(), values.end()));
		}

		/// @}

		/// @brief Erases values.
		/// @{
		_MSTD_CONSTEXPR20 iterator erase(const const_iterator pos) { return _from_base(_base::erase(_base_pos(pos))); }

		_MSTD_CONSTEXPR20 iterator erase(const const_iterator first, const const_iterator last) {
			return _from_base(_base::erase(_base_pos(first), _base_pos(last)));
		}

		/// @}

		/// @brief Swaps the values.
		_MSTD_CONSTEXPR20 void swap(bool_vector& other) noexcept { _base::swap(other); }

		/// @brief Access to values.
		/// @{
		[[nodiscard]] _MSTD_CONSTEXPR20 bool& operator[](const size_type idx) { return _base::operator[](idx).value; }

		[[nodiscard]] _MSTD_CONSTEXPR20 const bool& operator[](const size_type idx) const { return _base::operator[](idx).value; }

		[[nodiscard]] _MSTD_CONSTEXPR20 bool& at(const size_type idx) { return _base::at(idx).value; }

		[[nodiscard]] _MSTD_CONSTEXPR20 const bool& at(const size_type idx) const { return _base::at(idx).value; }

		[[nodiscard]] _MSTD_CONSTEXPR20 bool& front() { return _base::front().value; }

		[[nodiscard]] _MSTD_CONSTEXPR20 const bool& front() const { return _base::front().value; }

		[[nodiscard]] _MSTD_CONSTEXPR20 bool& back() { return _base::back().value; }

		[[nodiscard]] _MSTD_CONSTEXPR20 const bool& back() const { return _base::back().value; }

		[[nodiscard]] bool* data() noexcept { return reinterpret_cast<bool*>(_base::data()); }

		[[nodiscard]] const bool* data() const noexcept { return reinterpret_cast<const bool*>(_base::data()); }

		/// @}

		/// @brief Iterators.
		/// @{
		[[nodiscard]] _MSTD_CONSTEXPR20 iterator begin() noexcept { return iterator(_base::data()); }

		[[nodiscard]] _MSTD_CONSTEXPR20 const_iterator begin() const noexcept { return const_iterator(_base::data()); }

		[[nodiscard]] _MSTD_CONSTEXPR20 const_iterator cbegin() const noexcept { return begin(); }

		[[nodiscard]] _MSTD_CONSTEXPR20 iterator end() noexcept { return iterator(_base::data() + size()); }

		[[nodiscard]] _MSTD_CONSTEXPR20 const_iterator end() const noexcept { return const_iterator(_base::data() + size()); }

		[[nodiscard]] _MSTD_CONSTEXPR20 const_iterator cend() const noexcept { return end(); }

		[[nodiscard]] _MSTD_CONSTEXPR20 reverse_iterator rbegin() noexcept { return reverse_iterator(end()); }

		[[nodiscard]] _MSTD_CONSTEXPR20 const_reverse_iterator rbegin() const noexcept { return const_reverse_iterator(end()); }

		[[nodiscard]] _MSTD_CONSTEXPR20 const_reverse_iterator crbegin() const noexcept { return rbegin(); }

		[[nodiscard]] _MSTD_CONSTEXPR20 reverse_iterator rend() noexcept { return reverse_iterator(begin()); }

		[[nodiscard]] _MSTD_CONSTEXPR20 const_reverse_iterator rend() const noexcept { return const_reverse_iterator(begin()); }

		[[nodiscard]] _MSTD_CONSTEXPR20 const_reverse_iterator crend() const noexcept { return rend(); }

		/// @}

		/// @brief Allocator of bool.
		[[nodiscard]] _MSTD_CONSTEXPR20 allocator_type get_allocator() const noexcept {
			return allocator_type(_base::get_allocator());
		}

		/// @brief Comparison of values.
		/// @{
		[[nodiscard]] _MSTD_CONSTEXPR20 bool operator==(const bool_vector& other) const {
			return static_cast<const _base&>(*this) == static_cast<const _base&>(other);
		}

#if _MSTD_HAS_CXX20
		[[nodiscard]] constexpr auto operator<=>(const bool_vector& other) const {
			return static_cast<const _base&>(*this) <=> static_cast<const _base&>(other);
		}
#else
		[[nodiscard]] bool operator<(const bool_vector& other) const {
			return static_cast<const _base&>(*this) < static_cast<const _base&>(other);
		}
#endif
		/// @}
	};

	/// @brief std::vector of T, bool_vector for bool.
	template<class T, class Allocator>
	using vector_of = std::conditional_t<std::is_same_v<T, bool>, bool_vector<Allocator>, std::vector<T, Allocator>>;
} // namespace mstd::utils

/// @}

#endif
