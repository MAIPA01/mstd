/*
 * mstd - Maipa's Standard Library
 *
 * Licensed under the BSD 3-Clause License with Attribution Requirement.
 * See the LICENSE file for details: https://github.com/MAIPA01/mstd/blob/main/LICENSE
 *
 * Copyright (c) 2025, Patryk Antosik (MAIPA01)
 */

#pragma once
#ifndef _MSTD_EXPECTED_HPP_
#define _MSTD_EXPECTED_HPP_

#include <mstd/config.hpp>

#include <cstdint>
#include <functional>
#include <initializer_list>
#include <memory>
#include <new>
#include <type_traits>
#include <utility>

#ifdef __cpp_lib_expected
#include <expected>
#endif

#include <fmt/format.h>

#include <mstd/assert.hpp>
#include <mstd/management_utils.hpp>

/**
 * @defgroup mstd_management_expected expected
 * @ingroup mstd_management
 * @brief Value or error (<mstd/expected.hpp>): std::expected of C++23 for every standard.
 * @details It is the same type in every standard (never an alias of std::expected), so libraries built with different ones
 * can exchange it. The interface is the one of std::expected with two differences:
 * - Nothing is thrown. Access to a value or an error which is not there is a mistake of the programmer: value(), operator*,
 *   operator-> and error() check it with mstd_assert. A program which goes on after such an assert (release builds) has
 *   undefined behavior.
 * - An error can be compared without unexpected: result == error.
 * @{
 */
namespace mstd {
	template<class T, class E>
	class expected;
	template<class E>
	class unexpected;

	/// @brief Tag of the constructors which create the error in place.
	struct unexpect_t {
		explicit unexpect_t() = default;
	};

	/// @brief Tag of the constructors which create the error in place.
	inline constexpr unexpect_t unexpect {};

	namespace utils {
#pragma region EXPECTED_TRAITS

		/// @brief expected<T, E> of mstd, std::expected<T, E> (C++23), unexpected<E>.
		/// @{
		template<class T>
		struct is_expected : std::false_type {};

		template<class T, class E>
		struct is_expected<expected<T, E>> : std::true_type {};

		template<class T>
		struct is_std_expected : std::false_type {};

#ifdef __cpp_lib_expected
		template<class T, class E>
		struct is_std_expected<std::expected<T, E>> : std::true_type {};
#endif

		template<class T>
		struct is_any_expected : std::disjunction<is_expected<T>, is_std_expected<T>> {};

		template<class T>
		struct is_unexpected : std::false_type {};

		template<class E>
		struct is_unexpected<unexpected<E>> : std::true_type {};

		/// @}

		/// @brief Value of expected<void, E>.
		struct expected_void {};

		/// @brief Type stored as the value of expected<T, E>.
		template<class T>
		using expected_value_t = std::conditional_t<std::is_void_v<T>, expected_void, T>;

		/// @brief Error of an expected or unexpected with the value category of From.
		template<class From>
		using error_of_t = decltype(std::declval<From>().error());

		/// @brief True if a == b can be used as a condition.
		/// @{
		template<class A, class B, class = void>
		inline constexpr bool is_comparable_v = false;
		template<class A, class B>
		inline constexpr bool
		  is_comparable_v<A, B, std::void_t<decltype(static_cast<bool>(std::declval<const A&>() == std::declval<const B&>()))>> =
			true;
		/// @}

		/// @brief What a value of another type is compared with: nothing, the value, the error or the one which is there.
		enum class expected_comparison : uint8_t { None, Value, Error, Content };

		/// @brief Comparison of expected<T, E> with U: E means the error, other types the value if it is possible (T always).
		template<class T, class E, class U>
		constexpr expected_comparison compared_with() noexcept {
				if constexpr (is_any_expected<U>::value || is_unexpected<U>::value) { return expected_comparison::None; }
				else if constexpr (std::is_same_v<std::remove_cv_t<T>, E>) {
					return is_comparable_v<E, U> ? expected_comparison::Content : expected_comparison::None;
				}
				else if constexpr (std::is_same_v<U, E>) {
					return is_comparable_v<E, E> ? expected_comparison::Error : expected_comparison::None;
				}
				else if constexpr (std::is_same_v<U, std::remove_cv_t<T>>) {
					return is_comparable_v<T, T> ? expected_comparison::Value : expected_comparison::None;
				}
				else if constexpr (is_comparable_v<T, U>) { return expected_comparison::Value; }
				else { return is_comparable_v<E, U> ? expected_comparison::Error : expected_comparison::None; }
		}

		/// @brief True if expected<T, E> can be compared with U.
		template<class T, class E, class U>
		inline constexpr bool is_compared_v = compared_with<T, E, U>() != expected_comparison::None;

		/// @brief True if T can be created from From, whatever its value category is.
		template<class T, class From>
		struct is_constructible_from_any
			: std::disjunction<std::is_constructible<T, From&>, std::is_constructible<T, From>,
				std::is_constructible<T, const From&>, std::is_constructible<T, const From>, std::is_convertible<From&, T>,
				std::is_convertible<From, T>, std::is_convertible<const From&, T>, std::is_convertible<const From, T>> {};

		/// @brief True if T can be created from the value of From, for void if From has no value too.
		/// @{
		template<class T, class From, class = void>
		struct is_constructible_from_value : std::is_constructible<T, decltype(*std::declval<From>())> {};

		template<class T, class From>
		struct is_constructible_from_value<T, From, std::enable_if_t<std::is_void_v<T>>>
			: std::is_void<typename remove_cvref_t<From>::value_type> {};

		/// @}

		/// @brief True if E can be created from the error of From.
		template<class E, class From>
		struct is_constructible_from_error : std::is_constructible<E, error_of_t<From>> {};

		/// @brief True if the error of From converts implicitly to E.
		template<class E, class From>
		struct is_convertible_from_error : std::is_convertible<error_of_t<From>, E> {};

		/// @brief True if expected<T, E> can be created from the expected From: from its value and error, not from it as a whole.
		template<class T, class E, class From>
		struct is_expected_source : std::conjunction<is_any_expected<remove_cvref_t<From>>,
									  std::negation<std::is_same<remove_cvref_t<From>, expected<T, E>>>,
									  is_constructible_from_value<T, From>, is_constructible_from_error<E, From>,
									  std::disjunction<std::is_void<T>, std::is_same<std::remove_cv_t<T>, bool>,
										std::negation<is_constructible_from_any<T, remove_cvref_t<From>>>>,
									  std::negation<is_constructible_from_any<unexpected<E>, remove_cvref_t<From>>>> {};

		/// @brief True if the value and error of From convert implicitly.
		template<class T, class E, class From>
		struct is_implicit_source
			: std::conjunction<std::disjunction<std::is_void<T>, std::is_convertible<decltype(*std::declval<From>()), T>>,
				is_convertible_from_error<E, From>> {};

		/// @brief True if U creates the value of expected<T, E>.
		template<class T, class E, class U>
		struct is_expected_value
			: std::conjunction<std::negation<std::is_same<remove_cvref_t<U>, std::in_place_t>>,
				std::negation<std::is_same<remove_cvref_t<U>, expected<T, E>>>,
				std::negation<std::is_same<remove_cvref_t<U>, unexpect_t>>, std::negation<is_unexpected<remove_cvref_t<U>>>,
				std::negation<std::conjunction<std::is_same<std::remove_cv_t<T>, bool>, is_any_expected<remove_cvref_t<U>>>>,
				std::is_constructible<T, U>> {};

		/// @brief True if the unexpected From creates the error E.
		template<class E, class From>
		struct is_unexpected_source
			: std::conjunction<is_unexpected<remove_cvref_t<From>>, is_constructible_from_error<E, From>> {};

		/// @brief True if the old content can be brought back when creating the new one throws.
		template<class T, class E, class New, class Arg>
		struct is_replaceable : std::disjunction<std::is_nothrow_constructible<New, Arg>, std::is_nothrow_move_constructible<T>,
								  std::is_nothrow_move_constructible<E>> {};

		/// @brief True if U can be assigned to the value of expected<T, E>.
		template<class T, class E, class U>
		struct is_expected_assignable : std::conjunction<std::negation<std::is_same<remove_cvref_t<U>, expected<T, E>>>,
										  std::negation<is_unexpected<remove_cvref_t<U>>>, std::is_constructible<T, U>,
										  std::is_assignable<T&, U>, is_replaceable<T, E, T, U>> {};

		/// @brief True if the unexpected From can be assigned to the error E.
		/// @{
		template<class T, class E, class From, class = void>
		struct is_unexpected_assignable : std::false_type {};

		template<class T, class E, class From>
		struct is_unexpected_assignable<T, E, From, std::enable_if_t<is_unexpected_source<E, From>::value>>
			: std::conjunction<std::is_assignable<E&, error_of_t<From>>, is_replaceable<T, E, E, error_of_t<From>>> {};

		/// @}

		/// @brief True if expected<T, E> can be swapped.
		template<class T, class E>
		inline constexpr bool is_expected_swappable_v =
		  std::is_swappable_v<T> && std::is_swappable_v<E> && std::is_move_constructible_v<T> &&
		  std::is_move_constructible_v<E> && (std::is_nothrow_move_constructible_v<T> || std::is_nothrow_move_constructible_v<E>);

		/// @brief True if swapping expected<T, E> does not throw.
		template<class T, class E>
		inline constexpr bool is_nothrow_expected_swappable_v =
		  std::is_nothrow_swappable_v<T> && std::is_nothrow_swappable_v<E> && std::is_nothrow_move_constructible_v<T> &&
		  std::is_nothrow_move_constructible_v<E>;
#pragma endregion

#pragma region EXPECTED_STORAGE

		/// @brief Tags of the constructors: nothing yet, content of the same or another expected, result of a function.
		/// @{
		struct expected_none_t {};

		struct expected_copy_t {};

		struct expected_convert_t {};

		struct expected_invoke_value_t {};

		struct expected_invoke_error_t {};

		/// @}

		/// @brief True for the tags of the results of a function.
		template<class Tag>
		inline constexpr bool is_expected_invoke_v =
		  std::is_same_v<Tag, expected_invoke_value_t> || std::is_same_v<Tag, expected_invoke_error_t>;

		/// @brief Creates an object in the memory of object.
		template<class T, class... Args>
		_MSTD_CONSTEXPR20 void create_object(T& object, Args&&... args) noexcept(std::is_nothrow_constructible_v<T, Args...>) {
#if _MSTD_HAS_CXX20
			std::construct_at(std::addressof(object), std::forward<Args>(args)...);
#else
			::new (const_cast<void*>(static_cast<const volatile void*>(std::addressof(object)))) T(std::forward<Args>(args)...);
#endif
		}

		/// @brief Destroys old_object and creates new_object, old_object is still there if creating it throws.
		template<class New, class Old, class... Args>
		_MSTD_CONSTEXPR20 void replace_object(New& new_object, Old& old_object, Args&&... args) {
				if constexpr (std::is_nothrow_constructible_v<New, Args...>) {
					std::destroy_at(std::addressof(old_object));
					create_object(new_object, std::forward<Args>(args)...);
				}
				else if constexpr (std::is_nothrow_move_constructible_v<New>) {
					New temporary(std::forward<Args>(args)...);
					std::destroy_at(std::addressof(old_object));
					create_object(new_object, std::move(temporary));
				}
				else {
					Old backup(std::move(old_object));
					std::destroy_at(std::addressof(old_object));
					_MSTD_TRY { create_object(new_object, std::forward<Args>(args)...); }
					_MSTD_CATCH_ALL {
						create_object(old_object, std::move(backup));
						_MSTD_RETHROW;
					}
				}
		}

		/// @brief std::invoke, constexpr also in C++17 (without pointers to members).
		template<class F, class... Args>
		constexpr decltype(auto) constexpr_invoke(F&& func, Args&&... args) {
				if constexpr (std::is_member_pointer_v<remove_cvref_t<F>>) {
					return std::invoke(std::forward<F>(func), std::forward<Args>(args)...);
				}
				else { return std::forward<F>(func)(std::forward<Args>(args)...); }
		}

		/// @brief Memory of the value and error, the destructor does nothing (it is trivial if theirs are).
		/// @{
		template<class T, class E, bool = std::is_trivially_destructible_v<T> && std::is_trivially_destructible_v<E>>
		union expected_union {
			constexpr explicit expected_union(const expected_none_t) noexcept : none() {}

			template<class... Args>
			constexpr explicit expected_union(const std::in_place_t, Args&&... args) : value(std::forward<Args>(args)...) {}

			template<class... Args>
			constexpr explicit expected_union(const unexpect_t, Args&&... args) : error(std::forward<Args>(args)...) {}

			template<class... Args>
			constexpr explicit expected_union(const expected_invoke_value_t, Args&&... args)
				: value(constexpr_invoke(std::forward<Args>(args)...)) {}

			template<class... Args>
			constexpr explicit expected_union(const expected_invoke_error_t, Args&&... args)
				: error(constexpr_invoke(std::forward<Args>(args)...)) {}

			char none;
			T value;
			E error;
		};

		template<class T, class E>
		union expected_union<T, E, false> {
			constexpr explicit expected_union(const expected_none_t) noexcept : none() {}

			template<class... Args>
			constexpr explicit expected_union(const std::in_place_t, Args&&... args) : value(std::forward<Args>(args)...) {}

			template<class... Args>
			constexpr explicit expected_union(const unexpect_t, Args&&... args) : error(std::forward<Args>(args)...) {}

			template<class... Args>
			constexpr explicit expected_union(const expected_invoke_value_t, Args&&... args)
				: value(constexpr_invoke(std::forward<Args>(args)...)) {}

			template<class... Args>
			constexpr explicit expected_union(const expected_invoke_error_t, Args&&... args)
				: error(constexpr_invoke(std::forward<Args>(args)...)) {}

			expected_union(const expected_union&)			 = default;
			expected_union(expected_union&&)				 = default;
			expected_union& operator=(const expected_union&) = default;
			expected_union& operator=(expected_union&&)		 = default;

			_MSTD_CONSTEXPR20 ~expected_union() {} // NOLINT(modernize-use-equals-default): it would be deleted

			char none;
			T value;
			E error;
		};

		/// @}

		/// @brief Value or error with its state, does not destroy them: an exception of a constructor leaves nothing to destroy.
		template<class T, class E>
		struct expected_storage {
			template<class... Args>
			constexpr explicit expected_storage(const std::in_place_t tag, Args&&... args)
				: content(tag, std::forward<Args>(args)...), is_value(true) {}

			template<class... Args>
			constexpr explicit expected_storage(const unexpect_t tag, Args&&... args)
				: content(tag, std::forward<Args>(args)...), is_value(false) {}

			template<class... Args>
			constexpr explicit expected_storage(const expected_invoke_value_t tag, Args&&... args)
				: content(tag, std::forward<Args>(args)...), is_value(true) {}

			template<class... Args>
			constexpr explicit expected_storage(const expected_invoke_error_t tag, Args&&... args)
				: content(tag, std::forward<Args>(args)...), is_value(false) {}

			template<class Storage>
			_MSTD_CONSTEXPR20 expected_storage(const expected_copy_t, Storage&& other)
				: content(expected_none_t()), is_value(other.is_value) {
					if (is_value) { create_object(content.value, std::forward<Storage>(other).content.value); }
					else { create_object(content.error, std::forward<Storage>(other).content.error); }
			}

			template<class From>
			_MSTD_CONSTEXPR20 expected_storage(const expected_convert_t, From&& other)
				: content(expected_none_t()), is_value(other.has_value()) {
					if (!is_value) { create_object(content.error, std::forward<From>(other).error()); }
					else if constexpr (std::is_same_v<T, expected_void>) { create_object(content.value); }
					else { create_object(content.value, *std::forward<From>(other)); }
			}

			template<class Arg>
			_MSTD_CONSTEXPR20 void assign_value(Arg&& value) {
					if (is_value) { content.value = std::forward<Arg>(value); }
					else {
						replace_object(content.value, content.error, std::forward<Arg>(value));
						is_value = true;
					}
			}

			template<class Arg>
			_MSTD_CONSTEXPR20 void assign_error(Arg&& error) {
					if (!is_value) { content.error = std::forward<Arg>(error); }
					else {
						replace_object(content.error, content.value, std::forward<Arg>(error));
						is_value = false;
					}
			}

			template<class Storage>
			_MSTD_CONSTEXPR20 void assign(Storage&& other) {
					if (other.is_value) { assign_value(std::forward<Storage>(other).content.value); }
					else { assign_error(std::forward<Storage>(other).content.error); }
			}

			_MSTD_CONSTEXPR20 void destroy() noexcept {
					if (is_value) { std::destroy_at(std::addressof(content.value)); }
					else { std::destroy_at(std::addressof(content.error)); }
			}

			template<class... Args>
			_MSTD_CONSTEXPR20 T& emplace_value(Args&&... args) noexcept {
				destroy();
				create_object(content.value, std::forward<Args>(args)...);
				is_value = true;
				return content.value;
			}

			_MSTD_CONSTEXPR20 void swap_content(expected_storage& other) {
				using std::swap;
					if (is_value && other.is_value) { swap(content.value, other.content.value); }
					else if (!is_value && !other.is_value) { swap(content.error, other.content.error); }
					else if (!is_value) { other.swap_content(*this); }
					else if constexpr (std::is_nothrow_move_constructible_v<E>) {
						E error(std::move(other.content.error));
						_replace_with_backup(other.content.value, other.content.error, error, content.value);
						std::destroy_at(std::addressof(content.value));
						create_object(content.error, std::move(error));
						is_value	   = false;
						other.is_value = true;
					}
					else {
						T value(std::move(content.value));
						_replace_with_backup(content.error, content.value, value, other.content.error);
						std::destroy_at(std::addressof(other.content.error));
						create_object(other.content.value, std::move(value));
						is_value	   = false;
						other.is_value = true;
					}
			}

			/// @brief Asserts of the access to the value and error.
			/// @{
			constexpr void check_value() const noexcept {
					if constexpr (fmt::is_formattable<E>::value) {
						mstd_assert(is_value, "There is no value, the error is: {}", content.error);
					}
					else { mstd_assert(is_value, "There is an error, not a value"); }
			}

			constexpr void check_error() const noexcept { mstd_assert(!is_value, "There is a value, not an error"); }

			/// @}

			expected_union<T, E> content;
			bool is_value;

		private:
			/// @brief Creates new_object from from in place of old_object, brings old_object back from backup if it throws.
			template<class New, class Old>
			static _MSTD_CONSTEXPR20 void _replace_with_backup(New& new_object, Old& old_object, Old& backup, New& from) {
				std::destroy_at(std::addressof(old_object));
				_MSTD_TRY { create_object(new_object, std::move(from)); }
				_MSTD_CATCH_ALL {
					create_object(old_object, std::move(backup));
					_MSTD_RETHROW;
				}
			}
		};

		/// @brief How a copy or move operation is done: by the compiler (also if it is deleted there), by expected or not at all.
		enum class expected_operation : uint8_t { Default, Custom, Deleted };

		/// @brief Copy constructor.
		/// @{
		template<class T, class E,
		  bool = (!std::is_trivially_copy_constructible_v<T> || !std::is_trivially_copy_constructible_v<E>) &&
				 std::is_copy_constructible_v<T> && std::is_copy_constructible_v<E>>
		struct expected_copy : expected_storage<T, E> {
			using expected_storage<T, E>::expected_storage;
		};

		template<class T, class E>
		struct expected_copy<T, E, true> : expected_storage<T, E> {
			using expected_storage<T, E>::expected_storage;

			_MSTD_CONSTEXPR20 expected_copy(const expected_copy& other) noexcept(std::is_nothrow_copy_constructible_v<T> &&
																				 std::is_nothrow_copy_constructible_v<E>)
				: expected_storage<T, E>(expected_copy_t(), static_cast<const expected_storage<T, E>&>(other)) {}

			expected_copy(expected_copy&&)				   = default;
			expected_copy& operator=(const expected_copy&) = default;
			expected_copy& operator=(expected_copy&&)	   = default;
			~expected_copy()							   = default;
		};

		/// @}

		/// @brief Move constructor.
		/// @{
		template<class T, class E,
		  bool = (!std::is_trivially_move_constructible_v<T> || !std::is_trivially_move_constructible_v<E>) &&
				 std::is_move_constructible_v<T> && std::is_move_constructible_v<E>>
		struct expected_move : expected_copy<T, E> {
			using expected_copy<T, E>::expected_copy;
		};

		template<class T, class E>
		struct expected_move<T, E, true> : expected_copy<T, E> {
			using expected_copy<T, E>::expected_copy;
			expected_move(const expected_move&) = default;

			_MSTD_CONSTEXPR20 expected_move(expected_move&& other) noexcept(std::is_nothrow_move_constructible_v<T> &&
																			std::is_nothrow_move_constructible_v<E>)
				: expected_copy<T, E>(expected_copy_t(), static_cast<expected_storage<T, E>&&>(other)) {}

			expected_move& operator=(const expected_move&) = default;
			expected_move& operator=(expected_move&&)	   = default;
			~expected_move()							   = default;
		};

		/// @}

		/// @brief Copy assignment.
		/// @{
		template<class T, class E>
		inline constexpr expected_operation expected_copy_assignment =
		  !(std::is_copy_constructible_v<T> && std::is_copy_constructible_v<E> && std::is_copy_assignable_v<T> &&
			std::is_copy_assignable_v<E> &&
			(std::is_nothrow_move_constructible_v<T> || std::is_nothrow_move_constructible_v<E>)) ?
			expected_operation::Deleted :
		  std::is_trivially_copy_constructible_v<T> && std::is_trivially_copy_constructible_v<E> &&
			  std::is_trivially_copy_assignable_v<T> && std::is_trivially_copy_assignable_v<E> ?
			expected_operation::Default :
			expected_operation::Custom;

		template<class T, class E, expected_operation = expected_copy_assignment<T, E>>
		struct expected_copy_assign : expected_move<T, E> {
			using expected_move<T, E>::expected_move;
		};

		template<class T, class E>
		struct expected_copy_assign<T, E, expected_operation::Custom> : expected_move<T, E> {
			using expected_move<T, E>::expected_move;
			expected_copy_assign(const expected_copy_assign&) = default;
			expected_copy_assign(expected_copy_assign&&)	  = default;

			_MSTD_CONSTEXPR20 expected_copy_assign& operator=(const expected_copy_assign& other) {
				this->assign(static_cast<const expected_storage<T, E>&>(other));
				return *this;
			}

			expected_copy_assign& operator=(expected_copy_assign&&) = default;
			~expected_copy_assign()									= default;
		};

		template<class T, class E>
		struct expected_copy_assign<T, E, expected_operation::Deleted> : expected_move<T, E> {
			using expected_move<T, E>::expected_move;
			expected_copy_assign(const expected_copy_assign&)			 = default;
			expected_copy_assign(expected_copy_assign&&)				 = default;
			expected_copy_assign& operator=(const expected_copy_assign&) = delete;
			expected_copy_assign& operator=(expected_copy_assign&&)		 = default;
			~expected_copy_assign()										 = default;
		};

		/// @}

		/// @brief Move assignment.
		/// @{
		template<class T, class E>
		inline constexpr expected_operation expected_move_assignment =
		  !(std::is_move_constructible_v<T> && std::is_move_constructible_v<E> && std::is_move_assignable_v<T> &&
			std::is_move_assignable_v<E> &&
			(std::is_nothrow_move_constructible_v<T> || std::is_nothrow_move_constructible_v<E>)) ?
			expected_operation::Deleted :
		  std::is_trivially_move_constructible_v<T> && std::is_trivially_move_constructible_v<E> &&
			  std::is_trivially_move_assignable_v<T> && std::is_trivially_move_assignable_v<E> ?
			expected_operation::Default :
			expected_operation::Custom;

		template<class T, class E, expected_operation = expected_move_assignment<T, E>>
		struct expected_move_assign : expected_copy_assign<T, E> {
			using expected_copy_assign<T, E>::expected_copy_assign;
		};

		template<class T, class E>
		struct expected_move_assign<T, E, expected_operation::Custom> : expected_copy_assign<T, E> {
			using expected_copy_assign<T, E>::expected_copy_assign;
			expected_move_assign(const expected_move_assign&)			 = default;
			expected_move_assign(expected_move_assign&&)				 = default;
			expected_move_assign& operator=(const expected_move_assign&) = default;

			_MSTD_CONSTEXPR20 expected_move_assign& operator=(
			  expected_move_assign&& other
			) noexcept(std::is_nothrow_move_constructible_v<T> && std::is_nothrow_move_constructible_v<E> &&
					   std::is_nothrow_move_assignable_v<T> && std::is_nothrow_move_assignable_v<E>) {
				this->assign(static_cast<expected_storage<T, E>&&>(other));
				return *this;
			}

			~expected_move_assign() = default;
		};

		template<class T, class E>
		struct expected_move_assign<T, E, expected_operation::Deleted> : expected_copy_assign<T, E> {
			using expected_copy_assign<T, E>::expected_copy_assign;
			expected_move_assign(const expected_move_assign&)			 = default;
			expected_move_assign(expected_move_assign&&)				 = default;
			expected_move_assign& operator=(const expected_move_assign&) = default;
			expected_move_assign& operator=(expected_move_assign&&)		 = delete;
			~expected_move_assign()										 = default;
		};

		/// @}

		/// @brief Destructor.
		/// @{
		template<class T, class E, bool = std::is_trivially_destructible_v<T> && std::is_trivially_destructible_v<E>>
		struct expected_base : expected_move_assign<T, E> {
			using expected_move_assign<T, E>::expected_move_assign;
		};

		template<class T, class E>
		struct expected_base<T, E, false> : expected_move_assign<T, E> {
			using expected_move_assign<T, E>::expected_move_assign;
			expected_base(const expected_base&)			   = default;
			expected_base(expected_base&&)				   = default;
			expected_base& operator=(const expected_base&) = default;
			expected_base& operator=(expected_base&&)	   = default;

			_MSTD_CONSTEXPR20 ~expected_base() { this->destroy(); }
		};

		/// @}
#pragma endregion

#pragma region EXPECTED_ACCESS

		/// @brief Functions of expected for every value category (Self) and for a value and void.
		struct expected_access {
			/// @brief func(value) or func() for void.
			template<class Self, class F>
			static constexpr decltype(auto) call_value(Self&& self, F&& func) {
					if constexpr (std::is_void_v<typename remove_cvref_t<Self>::value_type>) {
						return constexpr_invoke(std::forward<F>(func));
					}
					else { return constexpr_invoke(std::forward<F>(func), std::forward<Self>(self).content.value); }
			}

			/// @brief func(error).
			template<class Self, class F>
			static constexpr decltype(auto) call_error(Self&& self, F&& func) {
				return constexpr_invoke(std::forward<F>(func), std::forward<Self>(self).content.error);
			}

			/// @brief Result with the value of self.
			template<class Result, class Self>
			static constexpr Result with_value(Self&& self) {
					if constexpr (std::is_void_v<typename remove_cvref_t<Self>::value_type>) {
						static_cast<void>(self);
						return Result(std::in_place);
					}
					else { return Result(std::in_place, std::forward<Self>(self).content.value); }
			}

			/// @brief Implementation of the functions of expected.
			/// @{
			template<class Self, class F>
			static constexpr auto and_then(Self&& self, F&& func) {
				using result = remove_cvref_t<decltype(call_value(std::forward<Self>(self), std::forward<F>(func)))>;
				static_assert(is_expected<result>::value, "mstd::expected::and_then: the function has to return mstd::expected");
				static_assert(std::is_same_v<typename result::error_type, typename remove_cvref_t<Self>::error_type>,
				  "mstd::expected::and_then: the error type cannot change");
					if (!self.is_value) { return result(unexpect, std::forward<Self>(self).content.error); }
				return static_cast<result>(call_value(std::forward<Self>(self), std::forward<F>(func)));
			}

			template<class Self, class F>
			static constexpr auto or_else(Self&& self, F&& func) {
				using result = remove_cvref_t<decltype(call_error(std::forward<Self>(self), std::forward<F>(func)))>;
				static_assert(is_expected<result>::value, "mstd::expected::or_else: the function has to return mstd::expected");
				static_assert(std::is_same_v<typename result::value_type, typename remove_cvref_t<Self>::value_type>,
				  "mstd::expected::or_else: the value type cannot change");
					if (self.is_value) { return with_value<result>(std::forward<Self>(self)); }
				return static_cast<result>(call_error(std::forward<Self>(self), std::forward<F>(func)));
			}

			template<class Self, class F>
			static constexpr auto transform(Self&& self, F&& func) {
				using value	 = std::remove_cv_t<decltype(call_value(std::forward<Self>(self), std::forward<F>(func)))>;
				using result = expected<value, typename remove_cvref_t<Self>::error_type>;
					if (!self.is_value) { return result(unexpect, std::forward<Self>(self).content.error); }
					if constexpr (std::is_void_v<value>) {
						call_value(std::forward<Self>(self), std::forward<F>(func));
						return result(std::in_place);
					}
					else if constexpr (std::is_void_v<typename remove_cvref_t<Self>::value_type>) {
						return result(expected_invoke_value_t(), std::forward<F>(func));
					}
					else {
						return result(expected_invoke_value_t(), std::forward<F>(func), std::forward<Self>(self).content.value);
					}
			}

			template<class Self, class F>
			static constexpr auto transform_error(Self&& self, F&& func) {
				using error	 = std::remove_cv_t<decltype(call_error(std::forward<Self>(self), std::forward<F>(func)))>;
				using result = expected<typename remove_cvref_t<Self>::value_type, error>;
					if (self.is_value) { return with_value<result>(std::forward<Self>(self)); }
				return result(expected_invoke_error_t(), std::forward<F>(func), std::forward<Self>(self).content.error);
			}

#ifdef __cpp_lib_expected
			template<class Self>
			static constexpr auto to_std(Self&& self) {
				using result =
				  std::expected<typename remove_cvref_t<Self>::value_type, typename remove_cvref_t<Self>::error_type>;
					if (self.is_value) { return with_value<result>(std::forward<Self>(self)); }
				return result(std::unexpect, std::forward<Self>(self).content.error);
			}
#endif
			/// @}
		};

#pragma endregion
	} // namespace utils

#pragma region UNEXPECTED

	/**
	 * @brief Error for expected: return mstd::unexpected(error);
	 * @details Write it with mstd:: outside of the namespace: the headers of MSVC have an old function ::unexpected in C++17.
	 * @tparam E type of the error
	 */
	template<class E>
	class unexpected {
		static_assert(std::is_object_v<E> && !std::is_array_v<E> && std::is_same_v<E, std::remove_cv_t<E>> &&
						!utils::is_unexpected<E>::value,
		  "mstd::unexpected: the error has to be an object, not an array, const, volatile or unexpected");

	public:
		/// @brief Creates the error from another type.
		template<class G = E,
		  std::enable_if_t<std::conjunction_v<std::negation<std::is_same<remove_cvref_t<G>, unexpected>>,
							 std::negation<std::is_same<remove_cvref_t<G>, std::in_place_t>>, std::is_constructible<E, G>>,
			bool>		 = true>
		explicit constexpr unexpected(G&& error) noexcept(std::is_nothrow_constructible_v<E, G>)
			: _error(std::forward<G>(error)) {}

		/// @brief Creates the error in place from the arguments.
		/// @{
		template<class... Args, std::enable_if_t<std::is_constructible_v<E, Args...>, bool> = true>
		explicit constexpr unexpected(const std::in_place_t, Args&&... args) noexcept(std::is_nothrow_constructible_v<E, Args...>)
			: _error(std::forward<Args>(args)...) {}

		template<class U, class... Args,
		  std::enable_if_t<std::is_constructible_v<E, std::initializer_list<U>&, Args...>, bool> = true>
		explicit constexpr unexpected(const std::in_place_t, std::initializer_list<U> init, Args&&... args)
			: _error(init, std::forward<Args>(args)...) {}

		/// @}

		/// @brief The error.
		/// @{
		[[nodiscard]] constexpr E& error() & noexcept { return _error; }

		[[nodiscard]] constexpr const E& error() const& noexcept { return _error; }

		[[nodiscard]] constexpr E&& error() && noexcept { return std::move(_error); }

		[[nodiscard]] constexpr const E&& error() const&& noexcept { return std::move(_error); }

		/// @}

		/// @brief Swaps the errors.
		_MSTD_CONSTEXPR20 void swap(unexpected& other) noexcept(std::is_nothrow_swappable_v<E>) {
			using std::swap;
			swap(_error, other._error);
		}

		/// @brief Comparison of the errors.
		/// @{
		template<class E2, std::enable_if_t<utils::is_comparable_v<E, E2>, bool> = true>
		[[nodiscard]] friend constexpr bool operator==(const unexpected& a, const unexpected<E2>& b) {
			return static_cast<bool>(a._error == b.error());
		}

		template<class E2, std::enable_if_t<utils::is_comparable_v<E, E2>, bool> = true>
		[[nodiscard]] friend constexpr bool operator!=(const unexpected& a, const unexpected<E2>& b) {
			return !(a == b);
		}

		/// @}

	private:
		E _error;
	};

	/// @brief Type of the error from the argument (const char* for a literal).
	template<class E>
	unexpected(E) -> unexpected<E>;

	/// @brief Swaps the errors.
	template<class E, std::enable_if_t<std::is_swappable_v<E>, bool> = true>
	_MSTD_CONSTEXPR20 void swap(unexpected<E>& a, unexpected<E>& b) noexcept(noexcept(a.swap(b))) {
		a.swap(b);
	}

#pragma endregion

#pragma region EXPECTED

	/**
	 * @brief Value of type T or an error of type E (like std::expected of C++23, without exceptions).
	 * @tparam T type of the value (also void, see the specialization)
	 * @tparam E type of the error
	 */
	template<class T, class E>
	class [[nodiscard]] expected : private utils::expected_base<utils::expected_value_t<T>, E> {
		static_assert(std::is_object_v<T> && !std::is_array_v<T> && !std::is_same_v<std::remove_cv_t<T>, std::in_place_t> &&
						!std::is_same_v<std::remove_cv_t<T>, unexpect_t> && !utils::is_unexpected<std::remove_cv_t<T>>::value,
		  "mstd::expected: the value has to be an object (or void), not a reference (use a pointer), an array or a tag");
		static_assert(sizeof(unexpected<E>) != 0, "mstd::expected: wrong type of the error");

	private:
		using _base = utils::expected_base<utils::expected_value_t<T>, E>;

		template<class T2, class E2>
		friend class expected;
		friend struct utils::expected_access;

		/// @brief Creates the value or the error from the result of a function (also of a type which cannot be moved).
		template<class Tag, class... Args, std::enable_if_t<utils::is_expected_invoke_v<Tag>, bool> = true>
		explicit constexpr expected(const Tag tag, Args&&... args) : _base(tag, std::forward<Args>(args)...) {}

	public:
		/// @brief Types of the value and error.
		/// @{
		using value_type	  = T;
		using error_type	  = E;
		using unexpected_type = unexpected<E>;
		/// @}

		/// @brief expected with another value and the same error.
		template<class U>
		using rebind = expected<U, E>;

		/// @brief Creates a default value (only if T has a default constructor).
		template<class U = T, std::enable_if_t<std::is_default_constructible_v<U>, bool> = true>
		constexpr expected() noexcept(std::is_nothrow_default_constructible_v<T>) : _base(std::in_place) {}

		/// @brief Converts another expected, also std::expected (explicit if a conversion of the value or error is explicit).
		/// @{
		template<class From,
		  std::enable_if_t<std::conjunction_v<utils::is_expected_source<T, E, From>, utils::is_implicit_source<T, E, From>>,
			bool> = true>
		_MSTD_CONSTEXPR20 expected(From&& other) : _base(utils::expected_convert_t(), std::forward<From>(other)) {}

		template<class From, std::enable_if_t<std::conjunction_v<utils::is_expected_source<T, E, From>,
												std::negation<utils::is_implicit_source<T, E, From>>>,
							   bool> = true>
		explicit _MSTD_CONSTEXPR20 expected(From&& other) : _base(utils::expected_convert_t(), std::forward<From>(other)) {}

		/// @}

		/// @brief Creates a value from another type (explicit if the conversion to T is explicit).
		/// @{
		template<class U = std::remove_cv_t<T>,
		  std::enable_if_t<std::conjunction_v<utils::is_expected_value<T, E, U>, std::is_convertible<U, T>>, bool> = true>
		constexpr expected(U&& value) noexcept(std::is_nothrow_constructible_v<T, U>)
			: _base(std::in_place, std::forward<U>(value)) {}

		template<class U = std::remove_cv_t<T>,
		  std::enable_if_t<std::conjunction_v<utils::is_expected_value<T, E, U>, std::negation<std::is_convertible<U, T>>>,
			bool>		 = true>
		explicit constexpr expected(U&& value) noexcept(std::is_nothrow_constructible_v<T, U>)
			: _base(std::in_place, std::forward<U>(value)) {}

		/// @}

		/// @brief Creates an error from unexpected (explicit if the conversion of the error is explicit).
		/// @{
		template<class From,
		  std::enable_if_t<std::conjunction_v<utils::is_unexpected_source<E, From>, utils::is_convertible_from_error<E, From>>,
			bool> = true>
		constexpr expected(From&& error) noexcept(std::is_nothrow_constructible_v<E, utils::error_of_t<From>>)
			: _base(unexpect, std::forward<From>(error).error()) {}

		template<class From, std::enable_if_t<std::conjunction_v<utils::is_unexpected_source<E, From>,
												std::negation<utils::is_convertible_from_error<E, From>>>,
							   bool> = true>
		explicit constexpr expected(From&& error) noexcept(std::is_nothrow_constructible_v<E, utils::error_of_t<From>>)
			: _base(unexpect, std::forward<From>(error).error()) {}

		/// @}

		/// @brief Creates the value in place from the arguments.
		/// @{
		template<class... Args, std::enable_if_t<std::is_constructible_v<T, Args...>, bool> = true>
		explicit constexpr expected(const std::in_place_t, Args&&... args) noexcept(std::is_nothrow_constructible_v<T, Args...>)
			: _base(std::in_place, std::forward<Args>(args)...) {}

		template<class U, class... Args,
		  std::enable_if_t<std::is_constructible_v<T, std::initializer_list<U>&, Args...>, bool> = true>
		explicit constexpr expected(const std::in_place_t, std::initializer_list<U> init, Args&&... args)
			: _base(std::in_place, init, std::forward<Args>(args)...) {}

		/// @}

		/// @brief Creates the error in place from the arguments.
		/// @{
		template<class... Args, std::enable_if_t<std::is_constructible_v<E, Args...>, bool> = true>
		explicit constexpr expected(const unexpect_t, Args&&... args) noexcept(std::is_nothrow_constructible_v<E, Args...>)
			: _base(unexpect, std::forward<Args>(args)...) {}

		template<class U, class... Args,
		  std::enable_if_t<std::is_constructible_v<E, std::initializer_list<U>&, Args...>, bool> = true>
		explicit constexpr expected(const unexpect_t, std::initializer_list<U> init, Args&&... args)
			: _base(unexpect, init, std::forward<Args>(args)...) {}

		/// @}

		/// @brief Assigns a value.
		template<class U = std::remove_cv_t<T>, std::enable_if_t<utils::is_expected_assignable<T, E, U>::value, bool> = true>
		_MSTD_CONSTEXPR20 expected& operator=(U&& value) {
			this->assign_value(std::forward<U>(value));
			return *this;
		}

		/// @brief Assigns an error.
		template<class From,
		  std::enable_if_t<utils::is_unexpected_assignable<utils::expected_value_t<T>, E, From>::value, bool> = true>
		_MSTD_CONSTEXPR20 expected& operator=(From&& error) {
			this->assign_error(std::forward<From>(error).error());
			return *this;
		}

		/// @brief Destroys the value or error and creates a value in place (its constructor must be noexcept).
		/// @{
		template<class... Args, std::enable_if_t<std::is_nothrow_constructible_v<T, Args...>, bool> = true>
		_MSTD_CONSTEXPR20 T& emplace(Args&&... args) noexcept {
			return this->emplace_value(std::forward<Args>(args)...);
		}

		template<class U, class... Args,
		  std::enable_if_t<std::is_nothrow_constructible_v<T, std::initializer_list<U>&, Args...>, bool> = true>
		_MSTD_CONSTEXPR20 T& emplace(std::initializer_list<U> init, Args&&... args) noexcept {
			return this->emplace_value(init, std::forward<Args>(args)...);
		}

		/// @}

		/// @brief Swaps the content.
		template<class G = E, std::enable_if_t<utils::is_expected_swappable_v<utils::expected_value_t<T>, G>, bool> = true>
		_MSTD_CONSTEXPR20 void swap(
		  expected& other
		) noexcept(utils::is_nothrow_expected_swappable_v<utils::expected_value_t<T>, E>) {
			this->swap_content(other);
		}

		/// @brief True if there is a value.
		/// @{
		[[nodiscard]] constexpr bool has_value() const noexcept { return this->is_value; }

		constexpr explicit operator bool() const noexcept { return this->is_value; }

		/// @}

		/// @brief The value, asserts that there is one.
		/// @{
		[[nodiscard]] constexpr T* operator->() noexcept {
			this->check_value();
			return std::addressof(this->content.value);
		}

		[[nodiscard]] constexpr const T* operator->() const noexcept {
			this->check_value();
			return std::addressof(this->content.value);
		}

		[[nodiscard]] constexpr T& operator*() & noexcept {
			this->check_value();
			return this->content.value;
		}

		[[nodiscard]] constexpr const T& operator*() const& noexcept {
			this->check_value();
			return this->content.value;
		}

		[[nodiscard]] constexpr T&& operator*() && noexcept {
			this->check_value();
			return std::move(this->content.value);
		}

		[[nodiscard]] constexpr const T&& operator*() const&& noexcept {
			this->check_value();
			return std::move(this->content.value);
		}

		[[nodiscard]] constexpr T& value() & noexcept {
			this->check_value();
			return this->content.value;
		}

		[[nodiscard]] constexpr const T& value() const& noexcept {
			this->check_value();
			return this->content.value;
		}

		[[nodiscard]] constexpr T&& value() && noexcept {
			this->check_value();
			return std::move(this->content.value);
		}

		[[nodiscard]] constexpr const T&& value() const&& noexcept {
			this->check_value();
			return std::move(this->content.value);
		}

		/// @}

		/// @brief The value or, if there is an error, the argument converted to T.
		/// @{
		template<class U = std::remove_cv_t<T>>
		[[nodiscard]] constexpr std::remove_cv_t<T> value_or(U&& other) const& {
			return this->is_value ? this->content.value : static_cast<std::remove_cv_t<T>>(std::forward<U>(other));
		}

		template<class U = std::remove_cv_t<T>>
		[[nodiscard]] constexpr std::remove_cv_t<T> value_or(U&& other) && {
			return this->is_value ? std::move(this->content.value) : static_cast<std::remove_cv_t<T>>(std::forward<U>(other));
		}

		/// @}

		/// @brief The error, asserts that there is one.
		/// @{
		[[nodiscard]] constexpr E& error() & noexcept {
			this->check_error();
			return this->content.error;
		}

		[[nodiscard]] constexpr const E& error() const& noexcept {
			this->check_error();
			return this->content.error;
		}

		[[nodiscard]] constexpr E&& error() && noexcept {
			this->check_error();
			return std::move(this->content.error);
		}

		[[nodiscard]] constexpr const E&& error() const&& noexcept {
			this->check_error();
			return std::move(this->content.error);
		}

		/// @}

		/// @brief The error or, if there is a value, the argument converted to E.
		/// @{
		template<class G = E>
		[[nodiscard]] constexpr E error_or(G&& other) const& {
			return this->is_value ? static_cast<E>(std::forward<G>(other)) : this->content.error;
		}

		template<class G = E>
		[[nodiscard]] constexpr E error_or(G&& other) && {
			return this->is_value ? static_cast<E>(std::forward<G>(other)) : std::move(this->content.error);
		}

		/// @}

		/// @brief Result of func(value), which returns an expected with the same error type, or the error.
		/// @{
		template<class F>
		constexpr auto and_then(F&& func) & {
			return utils::expected_access::and_then(*this, std::forward<F>(func));
		}

		template<class F>
		constexpr auto and_then(F&& func) const& {
			return utils::expected_access::and_then(*this, std::forward<F>(func));
		}

		template<class F>
		constexpr auto and_then(F&& func) && {
			return utils::expected_access::and_then(std::move(*this), std::forward<F>(func));
		}

		template<class F>
		constexpr auto and_then(F&& func) const&& {
			return utils::expected_access::and_then(std::move(*this), std::forward<F>(func));
		}

		/// @}

		/// @brief The value or the result of func(error), which returns an expected with the same value type.
		/// @{
		template<class F>
		constexpr auto or_else(F&& func) & {
			return utils::expected_access::or_else(*this, std::forward<F>(func));
		}

		template<class F>
		constexpr auto or_else(F&& func) const& {
			return utils::expected_access::or_else(*this, std::forward<F>(func));
		}

		template<class F>
		constexpr auto or_else(F&& func) && {
			return utils::expected_access::or_else(std::move(*this), std::forward<F>(func));
		}

		template<class F>
		constexpr auto or_else(F&& func) const&& {
			return utils::expected_access::or_else(std::move(*this), std::forward<F>(func));
		}

		/// @}

		/// @brief expected with the result of func(value) as the value (also void) or with the error.
		/// @{
		template<class F>
		constexpr auto transform(F&& func) & {
			return utils::expected_access::transform(*this, std::forward<F>(func));
		}

		template<class F>
		constexpr auto transform(F&& func) const& {
			return utils::expected_access::transform(*this, std::forward<F>(func));
		}

		template<class F>
		constexpr auto transform(F&& func) && {
			return utils::expected_access::transform(std::move(*this), std::forward<F>(func));
		}

		template<class F>
		constexpr auto transform(F&& func) const&& {
			return utils::expected_access::transform(std::move(*this), std::forward<F>(func));
		}

		/// @}

		/// @brief expected with the value or with the result of func(error) as the error.
		/// @{
		template<class F>
		constexpr auto transform_error(F&& func) & {
			return utils::expected_access::transform_error(*this, std::forward<F>(func));
		}

		template<class F>
		constexpr auto transform_error(F&& func) const& {
			return utils::expected_access::transform_error(*this, std::forward<F>(func));
		}

		template<class F>
		constexpr auto transform_error(F&& func) && {
			return utils::expected_access::transform_error(std::move(*this), std::forward<F>(func));
		}

		template<class F>
		constexpr auto transform_error(F&& func) const&& {
			return utils::expected_access::transform_error(std::move(*this), std::forward<F>(func));
		}

		/// @}

#ifdef __cpp_lib_expected
		/// @brief std::expected with the same content (C++23), there is no conversion operator: std::expected<bool, E> would
		/// use operator bool instead of it.
		/// @{
		[[nodiscard]] constexpr std::expected<T, E> to_std() const& { return utils::expected_access::to_std(*this); }

		[[nodiscard]] constexpr std::expected<T, E> to_std() && { return utils::expected_access::to_std(std::move(*this)); }

		/// @}
#endif

		/// @brief True if both have equal values or both have equal errors.
		/// @{
		template<class T2, class E2,
		  std::enable_if_t<!std::is_void_v<T2> && utils::is_comparable_v<T, T2> && utils::is_comparable_v<E, E2>, bool> = true>
		[[nodiscard]] friend constexpr bool operator==(const expected& a, const expected<T2, E2>& b) {
				if (a.is_value != b.has_value()) { return false; }
			return a.is_value ? static_cast<bool>(a.content.value == *b) : static_cast<bool>(a.content.error == b.error());
		}

		template<class T2, class E2,
		  std::enable_if_t<!std::is_void_v<T2> && utils::is_comparable_v<T, T2> && utils::is_comparable_v<E, E2>, bool> = true>
		[[nodiscard]] friend constexpr bool operator!=(const expected& a, const expected<T2, E2>& b) {
			return !(a == b);
		}

		/// @}

		/// @brief Comparison with a value or an error without unexpected.
		/// @details False if there is a value and b is of the error type or if there is an error and b is a value. A type which
		/// is neither T nor E is compared with the value if they are comparable, otherwise with the error. If T and E are the
		/// same type, b is compared with the one which is there: use unexpected or has_value() to tell them apart.
		/// @{
		template<class U, std::enable_if_t<utils::is_compared_v<T, E, U>, bool> = true>
		[[nodiscard]] friend constexpr bool operator==(const expected& a, const U& b) {
			constexpr utils::expected_comparison comparison = utils::compared_with<T, E, U>();
				if constexpr (comparison == utils::expected_comparison::Content) {
					return a.is_value ? static_cast<bool>(a.content.value == b) : static_cast<bool>(a.content.error == b);
				}
				else if constexpr (comparison == utils::expected_comparison::Error) {
					return !a.is_value && static_cast<bool>(a.content.error == b);
				}
				else { return a.is_value && static_cast<bool>(a.content.value == b); }
		}

		template<class U, std::enable_if_t<utils::is_compared_v<T, E, U>, bool> = true>
		[[nodiscard]] friend constexpr bool operator==(const U& a, const expected& b) {
			return b == a;
		}

		template<class U, std::enable_if_t<utils::is_compared_v<T, E, U>, bool> = true>
		[[nodiscard]] friend constexpr bool operator!=(const expected& a, const U& b) {
			return !(a == b);
		}

		template<class U, std::enable_if_t<utils::is_compared_v<T, E, U>, bool> = true>
		[[nodiscard]] friend constexpr bool operator!=(const U& a, const expected& b) {
			return !(b == a);
		}

		/// @}

		/// @brief True if there is an error equal to the one of unexpected.
		/// @{
		template<class E2, std::enable_if_t<utils::is_comparable_v<E, E2>, bool> = true>
		[[nodiscard]] friend constexpr bool operator==(const expected& a, const unexpected<E2>& b) {
			return !a.is_value && static_cast<bool>(a.content.error == b.error());
		}

		template<class E2, std::enable_if_t<utils::is_comparable_v<E, E2>, bool> = true>
		[[nodiscard]] friend constexpr bool operator==(const unexpected<E2>& a, const expected& b) {
			return b == a;
		}

		template<class E2, std::enable_if_t<utils::is_comparable_v<E, E2>, bool> = true>
		[[nodiscard]] friend constexpr bool operator!=(const expected& a, const unexpected<E2>& b) {
			return !(a == b);
		}

		template<class E2, std::enable_if_t<utils::is_comparable_v<E, E2>, bool> = true>
		[[nodiscard]] friend constexpr bool operator!=(const unexpected<E2>& a, const expected& b) {
			return !(b == a);
		}

		/// @}
	};

	/**
	 * @brief Success or an error of type E: the result of a function without a value.
	 * @tparam E type of the error
	 */
	template<class E>
	class [[nodiscard]] expected<void, E> : private utils::expected_base<utils::expected_void, E> {
		static_assert(sizeof(unexpected<E>) != 0, "mstd::expected: wrong type of the error");

	private:
		using _base = utils::expected_base<utils::expected_void, E>;

		template<class T2, class E2>
		friend class expected;
		friend struct utils::expected_access;

		/// @brief Creates the value or the error from the result of a function (also of a type which cannot be moved).
		template<class Tag, class... Args, std::enable_if_t<utils::is_expected_invoke_v<Tag>, bool> = true>
		explicit constexpr expected(const Tag tag, Args&&... args) : _base(tag, std::forward<Args>(args)...) {}

	public:
		/// @brief Types of the value and error.
		/// @{
		using value_type	  = void;
		using error_type	  = E;
		using unexpected_type = unexpected<E>;
		/// @}

		/// @brief expected with another value and the same error.
		template<class U>
		using rebind = expected<U, E>;

		/// @brief There is a value.
		constexpr expected() noexcept : _base(std::in_place) {}

		/// @brief Converts another expected, also std::expected (explicit if a conversion of the value or error is explicit).
		/// @{
		template<class From,
		  std::enable_if_t<std::conjunction_v<utils::is_expected_source<void, E, From>, utils::is_implicit_source<void, E, From>>,
			bool> = true>
		_MSTD_CONSTEXPR20 expected(From&& other) : _base(utils::expected_convert_t(), std::forward<From>(other)) {}

		template<class From, std::enable_if_t<std::conjunction_v<utils::is_expected_source<void, E, From>,
												std::negation<utils::is_implicit_source<void, E, From>>>,
							   bool> = true>
		explicit _MSTD_CONSTEXPR20 expected(From&& other) : _base(utils::expected_convert_t(), std::forward<From>(other)) {}

		/// @}

		/// @brief Creates an error from unexpected (explicit if the conversion of the error is explicit).
		/// @{
		template<class From,
		  std::enable_if_t<std::conjunction_v<utils::is_unexpected_source<E, From>, utils::is_convertible_from_error<E, From>>,
			bool> = true>
		constexpr expected(From&& error) noexcept(std::is_nothrow_constructible_v<E, utils::error_of_t<From>>)
			: _base(unexpect, std::forward<From>(error).error()) {}

		template<class From, std::enable_if_t<std::conjunction_v<utils::is_unexpected_source<E, From>,
												std::negation<utils::is_convertible_from_error<E, From>>>,
							   bool> = true>
		explicit constexpr expected(From&& error) noexcept(std::is_nothrow_constructible_v<E, utils::error_of_t<From>>)
			: _base(unexpect, std::forward<From>(error).error()) {}

		/// @}

		/// @brief There is a value.
		explicit constexpr expected(const std::in_place_t) noexcept : _base(std::in_place) {}

		/// @brief Creates the error in place from the arguments.
		/// @{
		template<class... Args, std::enable_if_t<std::is_constructible_v<E, Args...>, bool> = true>
		explicit constexpr expected(const unexpect_t, Args&&... args) noexcept(std::is_nothrow_constructible_v<E, Args...>)
			: _base(unexpect, std::forward<Args>(args)...) {}

		template<class U, class... Args,
		  std::enable_if_t<std::is_constructible_v<E, std::initializer_list<U>&, Args...>, bool> = true>
		explicit constexpr expected(const unexpect_t, std::initializer_list<U> init, Args&&... args)
			: _base(unexpect, init, std::forward<Args>(args)...) {}

		/// @}

		/// @brief Assigns an error.
		template<class From, std::enable_if_t<utils::is_unexpected_assignable<utils::expected_void, E, From>::value, bool> = true>
		_MSTD_CONSTEXPR20 expected& operator=(From&& error) {
			this->assign_error(std::forward<From>(error).error());
			return *this;
		}

		/// @brief Destroys the error, there is a value after it.
		_MSTD_CONSTEXPR20 void emplace() noexcept { this->emplace_value(); }

		/// @brief Swaps the content.
		template<class G = E, std::enable_if_t<utils::is_expected_swappable_v<utils::expected_void, G>, bool> = true>
		_MSTD_CONSTEXPR20 void swap(expected& other) noexcept(utils::is_nothrow_expected_swappable_v<utils::expected_void, E>) {
			this->swap_content(other);
		}

		/// @brief True if there is a value.
		/// @{
		[[nodiscard]] constexpr bool has_value() const noexcept { return this->is_value; }

		constexpr explicit operator bool() const noexcept { return this->is_value; }

		/// @}

		/// @brief Only asserts that there is no error.
		/// @{
		constexpr void operator*() const noexcept { this->check_value(); }

		constexpr void value() const noexcept { this->check_value(); }

		/// @}

		/// @brief The error, asserts that there is one.
		/// @{
		[[nodiscard]] constexpr E& error() & noexcept {
			this->check_error();
			return this->content.error;
		}

		[[nodiscard]] constexpr const E& error() const& noexcept {
			this->check_error();
			return this->content.error;
		}

		[[nodiscard]] constexpr E&& error() && noexcept {
			this->check_error();
			return std::move(this->content.error);
		}

		[[nodiscard]] constexpr const E&& error() const&& noexcept {
			this->check_error();
			return std::move(this->content.error);
		}

		/// @}

		/// @brief The error or, if there is a value, the argument converted to E.
		/// @{
		template<class G = E>
		[[nodiscard]] constexpr E error_or(G&& other) const& {
			return this->is_value ? static_cast<E>(std::forward<G>(other)) : this->content.error;
		}

		template<class G = E>
		[[nodiscard]] constexpr E error_or(G&& other) && {
			return this->is_value ? static_cast<E>(std::forward<G>(other)) : std::move(this->content.error);
		}

		/// @}

		/// @brief Result of func(), which returns an expected with the same error type, or the error.
		/// @{
		template<class F>
		constexpr auto and_then(F&& func) & {
			return utils::expected_access::and_then(*this, std::forward<F>(func));
		}

		template<class F>
		constexpr auto and_then(F&& func) const& {
			return utils::expected_access::and_then(*this, std::forward<F>(func));
		}

		template<class F>
		constexpr auto and_then(F&& func) && {
			return utils::expected_access::and_then(std::move(*this), std::forward<F>(func));
		}

		template<class F>
		constexpr auto and_then(F&& func) const&& {
			return utils::expected_access::and_then(std::move(*this), std::forward<F>(func));
		}

		/// @}

		/// @brief The value or the result of func(error), which returns an expected with the same value type.
		/// @{
		template<class F>
		constexpr auto or_else(F&& func) & {
			return utils::expected_access::or_else(*this, std::forward<F>(func));
		}

		template<class F>
		constexpr auto or_else(F&& func) const& {
			return utils::expected_access::or_else(*this, std::forward<F>(func));
		}

		template<class F>
		constexpr auto or_else(F&& func) && {
			return utils::expected_access::or_else(std::move(*this), std::forward<F>(func));
		}

		template<class F>
		constexpr auto or_else(F&& func) const&& {
			return utils::expected_access::or_else(std::move(*this), std::forward<F>(func));
		}

		/// @}

		/// @brief expected with the result of func() as the value (also void) or with the error.
		/// @{
		template<class F>
		constexpr auto transform(F&& func) & {
			return utils::expected_access::transform(*this, std::forward<F>(func));
		}

		template<class F>
		constexpr auto transform(F&& func) const& {
			return utils::expected_access::transform(*this, std::forward<F>(func));
		}

		template<class F>
		constexpr auto transform(F&& func) && {
			return utils::expected_access::transform(std::move(*this), std::forward<F>(func));
		}

		template<class F>
		constexpr auto transform(F&& func) const&& {
			return utils::expected_access::transform(std::move(*this), std::forward<F>(func));
		}

		/// @}

		/// @brief expected with the value or with the result of func(error) as the error.
		/// @{
		template<class F>
		constexpr auto transform_error(F&& func) & {
			return utils::expected_access::transform_error(*this, std::forward<F>(func));
		}

		template<class F>
		constexpr auto transform_error(F&& func) const& {
			return utils::expected_access::transform_error(*this, std::forward<F>(func));
		}

		template<class F>
		constexpr auto transform_error(F&& func) && {
			return utils::expected_access::transform_error(std::move(*this), std::forward<F>(func));
		}

		template<class F>
		constexpr auto transform_error(F&& func) const&& {
			return utils::expected_access::transform_error(std::move(*this), std::forward<F>(func));
		}

		/// @}

#ifdef __cpp_lib_expected
		/// @brief std::expected with the same content (C++23), there is no conversion operator: std::expected<bool, E> would
		/// use operator bool instead of it.
		/// @{
		[[nodiscard]] constexpr std::expected<void, E> to_std() const& { return utils::expected_access::to_std(*this); }

		[[nodiscard]] constexpr std::expected<void, E> to_std() && { return utils::expected_access::to_std(std::move(*this)); }

		/// @}
#endif

		/// @brief True if both have no error or both have equal errors.
		/// @{
		template<class E2, std::enable_if_t<utils::is_comparable_v<E, E2>, bool> = true>
		[[nodiscard]] friend constexpr bool operator==(const expected& a, const expected<void, E2>& b) {
				if (a.is_value != b.has_value()) { return false; }
			return a.is_value || static_cast<bool>(a.content.error == b.error());
		}

		template<class E2, std::enable_if_t<utils::is_comparable_v<E, E2>, bool> = true>
		[[nodiscard]] friend constexpr bool operator!=(const expected& a, const expected<void, E2>& b) {
			return !(a == b);
		}

		/// @}

		/// @brief Comparison with an error without unexpected, false if there is no error.
		/// @{
		template<class U, std::enable_if_t<utils::is_compared_v<void, E, U>, bool> = true>
		[[nodiscard]] friend constexpr bool operator==(const expected& a, const U& b) {
			return !a.is_value && static_cast<bool>(a.content.error == b);
		}

		template<class U, std::enable_if_t<utils::is_compared_v<void, E, U>, bool> = true>
		[[nodiscard]] friend constexpr bool operator==(const U& a, const expected& b) {
			return b == a;
		}

		template<class U, std::enable_if_t<utils::is_compared_v<void, E, U>, bool> = true>
		[[nodiscard]] friend constexpr bool operator!=(const expected& a, const U& b) {
			return !(a == b);
		}

		template<class U, std::enable_if_t<utils::is_compared_v<void, E, U>, bool> = true>
		[[nodiscard]] friend constexpr bool operator!=(const U& a, const expected& b) {
			return !(b == a);
		}

		/// @}

		/// @brief True if there is an error equal to the one of unexpected.
		/// @{
		template<class E2, std::enable_if_t<utils::is_comparable_v<E, E2>, bool> = true>
		[[nodiscard]] friend constexpr bool operator==(const expected& a, const unexpected<E2>& b) {
			return !a.is_value && static_cast<bool>(a.content.error == b.error());
		}

		template<class E2, std::enable_if_t<utils::is_comparable_v<E, E2>, bool> = true>
		[[nodiscard]] friend constexpr bool operator==(const unexpected<E2>& a, const expected& b) {
			return b == a;
		}

		template<class E2, std::enable_if_t<utils::is_comparable_v<E, E2>, bool> = true>
		[[nodiscard]] friend constexpr bool operator!=(const expected& a, const unexpected<E2>& b) {
			return !(a == b);
		}

		template<class E2, std::enable_if_t<utils::is_comparable_v<E, E2>, bool> = true>
		[[nodiscard]] friend constexpr bool operator!=(const unexpected<E2>& a, const expected& b) {
			return !(b == a);
		}

		/// @}
	};

	/// @brief Swaps the content.
	template<class T, class E, std::enable_if_t<utils::is_expected_swappable_v<utils::expected_value_t<T>, E>, bool> = true>
	_MSTD_CONSTEXPR20 void swap(expected<T, E>& a, expected<T, E>& b) noexcept(noexcept(a.swap(b))) {
		a.swap(b);
	}

#pragma endregion
} // namespace mstd

/// @}
#endif
