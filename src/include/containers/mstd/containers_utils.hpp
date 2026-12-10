/*
 * mstd - Maipa's Standard Library
 *
 * Licensed under the BSD 3-Clause License with Attribution Requirement.
 * See the LICENSE file for details: https://github.com/MAIPA01/mstd/blob/main/LICENSE
 *
 * Copyright (c) 2025, Patryk Antosik (MAIPA01)
 */

#pragma once
#ifndef _MSTD_CONTAINERS_UTILS_HPP_
	#define _MSTD_CONTAINERS_UTILS_HPP_

	#include <mstd/config.hpp>

	#include <mstd/containers_libs.hpp>

	#include <mstd/management_utils.hpp>

/**
 * @defgroup mstd_containers_utils containers_utils
 * @ingroup mstd_containers
 * @brief Iterator traits and concepts (<mstd/containers_utils.hpp>).
 * @{
 */
namespace mstd {
	namespace utils {
		/// @brief Moves the element at index from to index to, shifting the elements between (no reallocation).
		template<class Iter>
		_MSTD_CONSTEXPR20 void move_element(const Iter first, const size_t from, const size_t to) {
			auto value = std::move_if_noexcept(first[from]);
				if (from < to) { std::move(first + from + 1, first + to + 1, first + from); }
				else { std::move_backward(first + to, first + from, first + from + 1); }
			first[to] = std::move(value);
		}
	} // namespace utils

	#pragma region IS_ITERATOR

	/// @brief Checks if T is an iterator (has std::iterator_traits).
	template<class, class = void>
	struct is_iterator : std::false_type {};

	/// @brief Specialization for iterators.
	template<class T>
	struct is_iterator<T, std::void_t<typename std::iterator_traits<T>::iterator_category> > : std::true_type {};

	/// @brief Value of is_iterator.
	template<class T>
	inline constexpr bool is_iterator_v = is_iterator<T>::value;

	#if _MSTD_HAS_CXX20
	/// @brief Iterator concept (C++20).
	template<class T> concept iterator = is_iterator_v<T>;
	#endif
	#pragma endregion

	#pragma region IS_ITERATOR_OF

	/// @brief Checks if Iter is an iterator of values convertible to T.
	template<class, class, class = void>
	struct is_iterator_of : std::false_type {};

	/// @brief Specialization for matching iterators.
	template<class Iter, class T>
	struct is_iterator_of<Iter, T,
	  std::void_t<std::enable_if_t<is_iterator_v<Iter> &&
								   (std::is_convertible_v<typename std::iterator_traits<Iter>::value_type, remove_cvref_t<T> > ||
									 std::is_same_v<typename std::iterator_traits<Iter>::value_type, remove_cvref_t<T> >)> > >
		: std::true_type {};

	/// @brief Value of is_iterator_of.
	template<class Iter, class T>
	inline constexpr bool is_iterator_of_v = is_iterator_of<Iter, T>::value;

	#if _MSTD_HAS_CXX20
	/// @brief Iterator of T concept (C++20).
	template<class Iter, class T> concept iterator_of = is_iterator_of_v<Iter, T>;
	#endif
	#pragma endregion

	#pragma region IS_SAME_WITHOUT_CVREF

	/// @brief Checks if T and U are the same after removing cv-qualifiers and references.
	template<class T, class U>
	struct is_same_without_cvref : std::is_same<remove_cvref_t<T>, remove_cvref_t<U> > {};

	/// @brief Specialization for the same types.
	template<class T>
	struct is_same_without_cvref<T, T> : std::true_type {};

	/// @brief Value of is_same_without_cvref.
	template<class T, class U>
	inline constexpr bool is_same_without_cvref_v = is_same_without_cvref<T, U>::value;

	#if _MSTD_HAS_CXX20
	/// @brief Same type without cv-qualifiers and references concept (C++20).
	template<class T, class U> concept same_without_cvref_as = mstd::is_same_without_cvref_v<T, U>;
	#endif
	#pragma endregion

} // namespace mstd

/// @}

#endif