/*
 * mstd - Maipa's Standard Library
 *
 * Licensed under the BSD 3-Clause License with Attribution Requirement.
 * See the LICENSE file for details: https://github.com/MAIPA01/mstd/blob/main/LICENSE
 *
 * Copyright (c) 2025, Patryk Antosik (MAIPA01)
 */

#pragma once
#ifndef _MSTD_ENUMS_HPP_
#define _MSTD_ENUMS_HPP_

#include <mstd/config.hpp>

#include <array>
#include <cstddef>
#include <cstdint>
#include <iterator>
#include <limits>
#include <string_view>
#include <type_traits>
#include <utility>

/**
 * @defgroup mstd_management_enums enums
 * @ingroup mstd_management
 * @brief Properties of enums and iteration over their named values (<mstd/enums.hpp>).
 * @details mstd::enum_range, mstd::enum_size and to_string(flags) work with:
 * - an enum of the ENUM macros (<mstd/macros.hpp>), it gives its enumerators itself;
 * - an enum of bits (used in mstd::flags) with the enumerator All (every named bit);
 * - an enum with the enumerators MinNum and MaxNum (the lowest and the highest value);
 * - any other enum with to_string and a fixed underlying type (enum class or enum : type): the values from -128 to 255
 *   which the type can hold are checked.
 *
 * Values without a name, the ones for which to_string (found by argument-dependent lookup) returns "UNKNOWN", are
 * skipped. For an enum with other names of these enumerators or with values out of this range specialize the variables
 * mstd::enum_all, mstd::enum_none, mstd::enum_min_num, mstd::enum_max_num or mstd::enum_values right after its
 * definition, in the global namespace: template<> inline constexpr auto mstd::enum_max_num<app::code> = app::code::Last;
 * mstd::enum_items has the values with their texts (enums of the ENUM macros).
 * @{
 */
namespace mstd {
	namespace utils {
		/// @brief Type of the properties of enums which are not known (e.g. mstd::enum_all of an enum without All).
		struct enum_unknown {};

		/// @brief True if a property of an enum is known: enum_known_v<decltype(enum_all<E>)>.
		template<class T>
		inline constexpr bool enum_known_v = !std::is_same_v<std::remove_cv_t<T>, enum_unknown>;

// has_enum_<name><E>: true if the types which depend on E are valid
#define _MSTD_ENUM_TRAIT(name, ...)                                          \
	template<class E, class = void>                                          \
	struct has_enum_##name : std::false_type {};                             \
	template<class E>                                                        \
	struct has_enum_##name<E, std::void_t<__VA_ARGS__>> : std::true_type {};

		_MSTD_ENUM_TRAIT(to_string, decltype(to_string(std::declval<E>())))
		_MSTD_ENUM_TRAIT(items, decltype(mstd_enum_items(std::declval<const E*>())))
		_MSTD_ENUM_TRAIT(all, decltype(E::All))
		_MSTD_ENUM_TRAIT(none, decltype(E::None))
		_MSTD_ENUM_TRAIT(min_max, decltype(E::MinNum), decltype(E::MaxNum))
		_MSTD_ENUM_TRAIT(fixed_type, decltype(E { 0 }))
#undef _MSTD_ENUM_TRAIT

		/// @brief Names of an enum without its own to_string (<mstd/enum_reflection.hpp> defines them).
		template<class E, class = void>
		struct enum_default_name {
			/// @brief True if the names are known.
			static constexpr bool known = false;
		};

		/// @brief True if values of E have names.
		template<class E>
		inline constexpr bool enum_has_names_v = has_enum_to_string<E>::value || enum_default_name<E>::known;

		/// @brief Name of the value ("UNKNOWN" for a value without a name): the result of to_string.
		template<class E>
		[[nodiscard]] constexpr decltype(auto) enum_name(const E value) {
				if constexpr (has_enum_to_string<E>::value) { return to_string(value); }
				else { return enum_default_name<E>::get(value); }
		}

		/// @brief True if the value has a name (every value of an enum without names).
		template<class E>
		[[nodiscard]] constexpr bool enum_has_name([[maybe_unused]] const E value) {
				if constexpr (enum_has_names_v<E>) { return std::string_view(enum_name(value)) != std::string_view("UNKNOWN"); }
				else { return true; }
		}

		/// @brief Unsigned integer of the bits of E (std::make_unsigned does not accept bool).
		template<class E>
		using enum_bits_t = std::make_unsigned_t<std::conditional_t<std::is_same_v<std::underlying_type_t<E>, bool>,
		  unsigned char, std::underlying_type_t<E>>>;

		/// @brief Lowest set bit.
		template<class T>
		[[nodiscard]] constexpr T lowest_bit(const T bits) noexcept {
			return static_cast<T>(bits & static_cast<T>(~bits + 1u));
		}

		/// @brief The bits without the lowest one.
		template<class T>
		[[nodiscard]] constexpr T without_lowest_bit(const T bits) noexcept {
			return static_cast<T>(bits & static_cast<T>(bits - 1u));
		}

		/// @brief Number of the set bits.
		template<class T>
		[[nodiscard]] constexpr size_t bits_count(T bits) noexcept {
			size_t count = 0;
				for (; bits != 0; bits = without_lowest_bit(bits)) { ++count; }
			return count;
		}

		/// @brief Default of mstd::enum_items.
		template<class E>
		[[nodiscard]] constexpr auto default_enum_items() noexcept {
				if constexpr (has_enum_items<E>::value) { return mstd_enum_items(static_cast<const E*>(nullptr)); }
				else { return enum_unknown {}; }
		}
	} // namespace utils

	/// @brief Enumerators of an enum of the ENUM macros with their texts, in the order of the definition (std::array of
	/// value and text, utils::enum_unknown for other enums): for (const auto& [value, text] : mstd::enum_items<E>).
	template<class E>
	inline constexpr auto enum_items = utils::default_enum_items<E>();

	namespace utils {
		/// @brief Kinds of enums: of the ENUM macros, of the ENUM_FLAGS macros and other ones.
		enum class enum_kind : uint8_t { Other, Numbers, Bits };

		/// @brief Kind of the enum.
		template<class E>
		[[nodiscard]] constexpr enum_kind kind_of_enum() noexcept {
				if constexpr (!enum_known_v<decltype(enum_items<E>)>) { return enum_kind::Other; }
				else { return enum_items<E>[0].is_bits ? enum_kind::Bits : enum_kind::Numbers; }
		}

		/// @brief Values of the items, from the lowest.
		template<class E, class Items, size_t... Indexes>
		[[nodiscard]] constexpr auto sorted_values(const Items& items, const std::index_sequence<Indexes...>) noexcept {
			std::array<E, sizeof...(Indexes)> values { items[Indexes].value... };
				for (size_t i = 1; i < values.size(); ++i) {
						for (size_t j = i; j != 0 && values[j] < values[j - 1]; --j) {
							const E value = values[j];
							values[j]	  = values[j - 1];
							values[j - 1] = value;
						}
				}
			return values;
		}

		/// @brief Default of mstd::enum_values: values of the enumerators of the ENUM macros, from the lowest.
		template<class E>
		[[nodiscard]] constexpr auto default_enum_values() noexcept {
				if constexpr (kind_of_enum<E>() == enum_kind::Other) { return enum_unknown {}; }
				else { return sorted_values<E>(enum_items<E>, std::make_index_sequence<enum_items<E>.size()>()); }
		}

		/// @brief Default of mstd::enum_all.
		template<class E>
		[[nodiscard]] constexpr auto default_enum_all() noexcept {
				if constexpr (kind_of_enum<E>() == enum_kind::Bits) {
					enum_bits_t<E> bits = 0;
						for (const E value : default_enum_values<E>()) {
							bits = static_cast<enum_bits_t<E>>(bits | static_cast<enum_bits_t<E>>(value));
						}
					return static_cast<E>(bits);
				}
				else if constexpr (has_enum_all<E>::value) { return E::All; }
				else { return enum_unknown {}; }
		}

		/// @brief Default of mstd::enum_none.
		template<class E>
		[[nodiscard]] constexpr auto default_enum_none() noexcept {
				if constexpr (kind_of_enum<E>() == enum_kind::Bits) { return static_cast<E>(0); }
				else if constexpr (has_enum_none<E>::value) { return E::None; }
				else { return enum_unknown {}; }
		}

		/// @brief Default of mstd::enum_min_num (Highest false) and mstd::enum_max_num (Highest true).
		template<class E, bool Highest>
		[[nodiscard]] constexpr auto default_enum_limit() noexcept {
				if constexpr (kind_of_enum<E>() == enum_kind::Numbers) {
					constexpr auto values = default_enum_values<E>();
					return values[Highest ? values.size() - 1 : 0];
				}
				else if constexpr (has_enum_min_max<E>::value) { return Highest ? E::MaxNum : E::MinNum; }
				else if constexpr (std::is_enum_v<E> && has_enum_fixed_type<E>::value && enum_has_names_v<E>) {
					using type		   = std::underlying_type_t<E>;
					using limits	   = std::numeric_limits<type>;
					constexpr int low  = limits::is_signed ? -128 : 0;
					constexpr int high = sizeof(type) == 1 ? static_cast<int>(limits::max()) : 255;
					return static_cast<E>(Highest ? high : low);
				}
				else { return enum_unknown {}; }
		}
	} // namespace utils

	/// @brief Every named bit of an enum of bits: the enumerator All (utils::enum_unknown for other enums). Specialize it
	/// for an enum with another name of All.
	template<class E>
	inline constexpr auto enum_all = utils::default_enum_all<E>();

	/// @brief Empty set of an enum of bits: the enumerator None (utils::enum_unknown without it). Specialize it for an
	/// enum with another name of None.
	template<class E>
	inline constexpr auto enum_none = utils::default_enum_none<E>();

	/// @brief Lowest value of an enum: MinNum or the start of the checked range (see the description of enums). Specialize
	/// it, together with enum_max_num, for an enum with another name of MinNum or with values out of that range.
	template<class E>
	inline constexpr auto enum_min_num = utils::default_enum_limit<E, false>();

	/// @brief Highest value of an enum: MaxNum or the end of the checked range, see enum_min_num.
	template<class E>
	inline constexpr auto enum_max_num = utils::default_enum_limit<E, true>();

	/// @brief Values of the enumerators from the lowest (std::array), known for enums of the ENUM macros and with
	/// <mstd/enum_reflection.hpp> (utils::enum_unknown for other enums). Specialize it for an enum with big gaps, or for
	/// an enum of bits with names of many bits: to_string(flags) uses them (e.g. ReadWrite).
	template<class E>
	inline constexpr auto enum_values = utils::default_enum_values<E>();

	/// @brief True if E is an enum of bits: mstd::enum_all is known.
	template<class E>
	inline constexpr bool is_bits_enum_v = std::is_enum_v<E> && utils::enum_known_v<decltype(enum_all<E>)>;

	/// @brief True if E is not an enum of bits and its values are known (enum_values, or enum_min_num and enum_max_num).
	template<class E>
	inline constexpr bool is_enumeration_v =
	  std::is_enum_v<E> && !is_bits_enum_v<E> &&
	  (utils::enum_known_v<decltype(enum_values<E>)> ||
		(utils::enum_known_v<decltype(enum_min_num<E>)> && utils::enum_known_v<decltype(enum_max_num<E>)>));

	/**
	 * @brief Range of the named values of an enum: the bits of enum_all (enum of bits), enum_values or the values from
	 * enum_min_num to enum_max_num.
	 * @details Use the variable mstd::enum_range: for (const auto value : mstd::enum_range<E>). Values without a name
	 * (to_string returns "UNKNOWN") are skipped. A forward range (std::ranges::forward_range in C++20), it holds no data.
	 * @tparam E the enum
	 */
	template<class E, class = void>
	class enum_range_t {
		static_assert(is_bits_enum_v<E> || is_enumeration_v<E>,
		  "the values of this enum are not known: add to_string and an underlying type, the enumerators MinNum and MaxNum "
		  "(or All), or specialize mstd::enum_values, mstd::enum_min_num and mstd::enum_max_num (or mstd::enum_all)");

		/// @brief Underlying integer of the enum.
		using _underlying_type = std::underlying_type_t<E>;
		/// @brief Unsigned integer of the bits.
		using _unsigned_type   = utils::enum_bits_t<E>;

	public:
		/// @brief Iterator over the named values.
		class iterator {
			/// @brief Bits left to visit (enum of bits) or the current value (MinNum to MaxNum).
			_unsigned_type _value = 0;
			/// @brief True after the last value (MinNum to MaxNum).
			bool _end			  = true;

			/// @brief Iterator at the given state, moved to the first named value.
			constexpr iterator(const _unsigned_type value, const bool end) : _value(value), _end(end) { _skip_unnamed(); }

			/// @brief Moves to the next value, without checking its name.
			constexpr void _step() noexcept {
					if constexpr (is_bits_enum_v<E>) {
						_value = utils::without_lowest_bit(_value);
						_end   = _value == 0;
					}
					else if (_value == static_cast<_unsigned_type>(enum_max_num<E>)) { _end = true; }
					else { ++_value; }
			}

			/// @brief Moves to the first named value (stays at a named one).
			constexpr void _skip_unnamed() {
					while (!_end && !utils::enum_has_name(**this)) { _step(); }
			}

			friend class enum_range_t;

		public:
			/// @brief Iterator category.
			using iterator_category		  = std::forward_iterator_tag;
			/// @brief Type of the values.
			using value_type			  = E;
			/// @brief Difference of iterators.
			using difference_type		  = std::ptrdiff_t;
			/// @brief Values are returned by value.
			using pointer				  = void;
			/// @brief Values are returned by value.
			using reference				  = E;

			/// @brief Iterator at the end.
			constexpr iterator() noexcept = default;

			/// @brief Current value.
			[[nodiscard]] constexpr E operator*() const noexcept {
				// values between MinNum and MaxNum (and bits of All) are checked by their names before they are returned
				// NOLINTBEGIN(clang-analyzer-optin.core.EnumCastOutOfRange)
					if constexpr (is_bits_enum_v<E>) { return static_cast<E>(utils::lowest_bit(_value)); }
					else { return static_cast<E>(_value); }
				// NOLINTEND(clang-analyzer-optin.core.EnumCastOutOfRange)
			}

			/// @brief Moves to the next named value.
			constexpr iterator& operator++() {
				_step();
				_skip_unnamed();
				return *this;
			}

			/// @brief Moves to the next named value, returns the previous position.
			constexpr iterator operator++(int) {
				iterator previous = *this;
				++*this;
				return previous;
			}

			/// @brief Checks if iterators are at the same value.
			[[nodiscard]] constexpr bool operator==(const iterator& other) const noexcept {
				return _end == other._end && (_end || _value == other._value);
			}

			/// @brief Negation of operator==.
			[[nodiscard]] constexpr bool operator!=(const iterator& other) const noexcept { return !(*this == other); }
		};

		/// @brief Same as iterator (the range cannot be changed).
		using const_iterator = iterator;

		/// @brief Iterator at the first named value.
		[[nodiscard]] constexpr iterator begin() const {
				if constexpr (is_bits_enum_v<E>) {
					const auto bits = static_cast<_unsigned_type>(enum_all<E>);
					return iterator(bits, bits == 0);
				}
				else {
					return iterator(static_cast<_unsigned_type>(enum_min_num<E>),
					  static_cast<_underlying_type>(enum_min_num<E>) > static_cast<_underlying_type>(enum_max_num<E>));
				}
		}

		/// @brief Iterator after the last value.
		[[nodiscard]] constexpr iterator end() const noexcept { return iterator(); }
	};

	/// @brief Range of the values of an enum with known enum_values (and not an enum of bits).
	template<class E>
	class enum_range_t<E, std::enable_if_t<!is_bits_enum_v<E> && utils::enum_known_v<decltype(enum_values<E>)>>> {
	public:
		/// @brief Iterator over the values.
		using iterator		 = const E*;
		/// @brief Same as iterator.
		using const_iterator = const E*;

		/// @brief Iterator at the first value.
		[[nodiscard]] constexpr iterator begin() const noexcept { return std::data(enum_values<E>); }

		/// @brief Iterator after the last value.
		[[nodiscard]] constexpr iterator end() const noexcept { return begin() + std::size(enum_values<E>); }
	};

	/// @brief Number of the named values of an enum (the values of mstd::enum_range), e.g. std::array<T,
	/// mstd::enum_size<E>()>.
	template<class E>
	[[nodiscard]] constexpr size_t enum_size() {
		size_t count = 0;
			for (auto it = enum_range_t<E>().begin(); it != enum_range_t<E>().end(); ++it) { ++count; }
		return count;
	}

	/// @brief Range of the named values of an enum: for (const auto value : mstd::enum_range<E>).
	template<class E>
	inline constexpr enum_range_t<E> enum_range {};
} // namespace mstd

/// @}

#endif
