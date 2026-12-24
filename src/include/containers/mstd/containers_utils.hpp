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

		/// @brief Key of an element for shift_indexes(), insert_ordered(), ...: the element or a member of the pair.
		/// @{
		struct whole_element {
			template<class T>
			constexpr const T& operator()(const T& element) const noexcept {
				return element; // NOLINT(bugprone-return-const-ref-from-parameter): it is an element of the container
			}
		};

		struct first_of_pair {
			template<class Pair>
			constexpr const auto& operator()(const Pair& element) const noexcept {
				return element.first;
			}
		};

		struct second_of_pair {
			template<class Pair>
			constexpr const auto& operator()(const Pair& element) const noexcept {
				return element.second;
			}
		};

		/// @}

		/// @brief Adds delta to the indexes in [first, last) after moving these elements of data by delta.
		template<class Data, class Map, class KeyOf>
		_MSTD_CONSTEXPR20 void shift_indexes(const Data& data, Map& indexes, const size_t first, const size_t last,
		  const std::ptrdiff_t delta, const KeyOf& key_of) {
				// many indexes: a pass over the map is faster than looking for every key
				if (last - first > indexes.size() / 2) {
						for (auto& element : indexes) {
								if (element.second >= first && element.second < last) {
									element.second += static_cast<size_t>(delta);
								}
						}
					return;
				}
				for (size_t i = first + static_cast<size_t>(delta); i != last + static_cast<size_t>(delta); ++i) {
					indexes.find(key_of(data[i]))->second = i;
				}
		}

		/**
		 * @brief Inserts the value before where to a vector with a map of indexes, returns its index.
		 *
		 * An element with the same key is moved there, Assign: it also gets the value. If an exception is thrown (memory, a
		 * copy of the value), nothing changes.
		 */
		template<bool Assign, class Data, class Map, class U, class KeyOf>
		_MSTD_CONSTEXPR20 size_t insert_ordered(Data& data, Map& indexes, const size_t where, U&& value, const KeyOf& key_of) {
			const size_t old_size = data.size();
			auto it				  = indexes.find(key_of(value));
				if (it == indexes.end()) {
					data.push_back(std::forward<U>(value));
						try {
							it = indexes.emplace(key_of(data.back()), old_size).first;
						}
						catch (...) {
							data.pop_back();
							throw;
						}
						if (where != old_size) {
							move_element(data.begin(), old_size, where);
							shift_indexes(data, indexes, where, old_size, 1, key_of);
							it->second = where;
						}
					return where;
				}

			// no reallocation, value can be a reference to an element (a move to itself would clear it)
			const size_t from = it->second, to = from < where ? where - 1 : where;
				if constexpr (Assign) {
						if (std::addressof(data[from]) != std::addressof(value)) { data[from] = std::forward<U>(value); }
				}
				if (from == to) { return to; }
			move_element(data.begin(), from, to);
				if (from < to) { shift_indexes(data, indexes, from + 1, to + 1, -1, key_of); }
				else { shift_indexes(data, indexes, to, from, 1, key_of); }
			it->second = to;
			return to;
		}

		/// @brief Moves the elements from old_size before where and removes the elements at the indexes from removed (see
		/// insert_ordered_range()).
		template<class Data, class Map, class KeyOf>
		_MSTD_CONSTEXPR20 void finish_ordered_range(Data& data, Map& indexes, size_t where, size_t old_size,
		  std::vector<size_t>& removed, const KeyOf& key_of) {
				if (removed.empty() && where == old_size) { return; }
			std::sort(removed.begin(), removed.end());
			const size_t first_changed = removed.empty() ? where : std::min(where, removed.front());

				if (!removed.empty()) {
					size_t to = removed.front(), next = 0;
						for (size_t from = to; from != data.size(); ++from) {
								if (next != removed.size() && removed[next] == from) { ++next; }
								else { data[to++] = std::move(data[from]); }
						}
					data.erase(std::next(data.begin(), static_cast<std::ptrdiff_t>(to)), data.end());

					const auto removed_before = [&removed](const size_t index) {
						return static_cast<size_t>(std::distance(removed.begin(),
						  std::lower_bound(removed.begin(), removed.end(), index)));
					};
					where -= removed_before(where);
					old_size -= removed_before(old_size);
				}
			const auto position = [&data](const size_t index) {
				return std::next(data.begin(), static_cast<std::ptrdiff_t>(index));
			};
			std::rotate(position(where), position(old_size), data.end());
				for (size_t i = first_changed; i != data.size(); ++i) { indexes.find(key_of(data[i]))->second = i; }
		}

		/**
		 * @brief Same as insert_ordered() of every value from the range one after another, but the indexes are recalculated
		 * only once.
		 *
		 * If an exception is thrown, the values from before it are inserted.
		 */
		template<bool Assign, class Data, class Map, class Iter, class KeyOf>
		_MSTD_CONSTEXPR20 void insert_ordered_range(Data& data, Map& indexes, const size_t where, Iter first, const Iter& last,
		  const KeyOf& key_of) {
			// new elements are added at the end, the ones replaced by them are removed later
			const size_t old_size = data.size();
			size_t indexed_size	  = old_size;
			std::vector<size_t> removed;
				try {
						for (; first != last; ++first) {
							data.emplace_back(*first);
							const auto [it, is_new] = indexes.emplace(key_of(data.back()), indexed_size);
								if (!is_new) {
									removed.push_back(it->second);
										if constexpr (!Assign) { data.back() = std::move(data[it->second]); }
									it->second = indexed_size;
								}
							++indexed_size;
						}
				}
				catch (...) {
					data.erase(std::next(data.begin(), static_cast<std::ptrdiff_t>(indexed_size)), data.end());
					finish_ordered_range(data, indexes, where, old_size, removed, key_of);
					throw;
				}
			finish_ordered_range(data, indexes, where, old_size, removed, key_of);
		}

		/// @brief Removes the element at the index from a vector, the element is not in the map of indexes any more.
		template<class Data, class Map, class KeyOf>
		_MSTD_CONSTEXPR20 void erase_ordered(Data& data, Map& indexes, const size_t index, const KeyOf& key_of) {
			const size_t old_size = data.size();
			data.erase(std::next(data.begin(), static_cast<std::ptrdiff_t>(index)));
			shift_indexes(data, indexes, index + 1, old_size, -1, key_of);
		}

		/// @brief Throws std::out_of_range for the missing key (or value), the message has it if it can be formatted.
		template<class K>
		[[noreturn]] void throw_not_found([[maybe_unused]] const K& key) {
				if constexpr (fmt::is_formattable<K>::value) { throw std::out_of_range(fmt::format("'{}' not found", key)); }
				else { throw std::out_of_range("key not found"); }
		}
	} // namespace utils

#pragma region HETEROGENEOUS_LOOKUP
	/// @brief True if T has the is_transparent member type (std::less<>, std::equal_to<>, mstd::string_hash, ...).
	template<class T, class = void>
	inline constexpr bool is_transparent_v = false;

	/// @brief Specialization for transparent types.
	template<class T>
	inline constexpr bool is_transparent_v<T, std::void_t<typename T::is_transparent>> = true;

	namespace utils {
		/// @brief True if Map has a transparent comparator (std::map<K, V, std::less<>>, ...).
		template<class Map, class = void>
		inline constexpr bool has_transparent_compare_v = false;

		/// @brief Specialization for maps with a comparator.
		template<class Map>
		inline constexpr bool has_transparent_compare_v<Map, std::void_t<typename Map::key_compare>> =
		  is_transparent_v<typename Map::key_compare>;

		/// @brief True if Map has a transparent hasher and key equal and the library supports it (C++20).
		template<class Map, class = void>
		inline constexpr bool has_transparent_hash_v = false;

		/// @brief Specialization for maps with a hasher.
		template<class Map>
		inline constexpr bool has_transparent_hash_v<Map, std::void_t<typename Map::hasher, typename Map::key_equal>> =
		  _MSTD_HAS_GENERIC_UNORDERED_LOOKUP && is_transparent_v<typename Map::hasher> &&
		  is_transparent_v<typename Map::key_equal>;
	} // namespace utils

	/**
	 * @brief True if Map can find keys of other types than its key_type (heterogeneous lookup).
	 *
	 * Ordered maps need a transparent comparator (std::map<K, V, std::less<>>), hashed maps a transparent hasher and
	 * key equal (std::unordered_map<K, V, mstd::string_hash, std::equal_to<>>, ordered_map, C++20 library).
	 */
	template<class Map>
	inline constexpr bool has_transparent_lookup_v = utils::has_transparent_compare_v<Map> || utils::has_transparent_hash_v<Map>;
#pragma endregion // HETEROGENEOUS_LOOKUP

#pragma region IS_ITERATOR

	/// @brief Checks if T is an iterator (has std::iterator_traits).
	template<class, class = void>
	struct is_iterator : std::false_type {};

	/// @brief Specialization for iterators.
	template<class T>
	struct is_iterator<T, std::void_t<typename std::iterator_traits<T>::iterator_category>> : std::true_type {};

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
								   (std::is_convertible_v<typename std::iterator_traits<Iter>::value_type, remove_cvref_t<T>> ||
									 std::is_same_v<typename std::iterator_traits<Iter>::value_type, remove_cvref_t<T>>)>>>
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
	struct is_same_without_cvref : std::is_same<remove_cvref_t<T>, remove_cvref_t<U>> {};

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
