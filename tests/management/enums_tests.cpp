#include <gtest/gtest.h>
#include <mstd/enums.hpp>
#include <mstd/flags.hpp>
#include <mstd/macros.hpp>
#include <pch.hpp>

#include <array>
#include <cstdint>
#include <iterator>
#include <string>
#include <string_view>
#include <vector>

namespace enums_test_types {
	// values with a gap (0) and negative values
	enum class code : int8_t { Lowest = -2, Low = -1, High = 1, Highest = 2, MinNum = Lowest, MaxNum = Highest };

	[[nodiscard]] constexpr std::string_view to_string(const code value) noexcept {
			switch (value) {
			case code::Lowest:	return "Lowest";
			case code::Low:		return "Low";
			case code::High:	return "High";
			case code::Highest: return "Highest";
			}
		return "UNKNOWN";
	}

	// std::make_unsigned does not accept bool
	enum class switch_state : bool { Off, On };

	[[nodiscard]] constexpr std::string_view to_string(const switch_state value) noexcept {
		return value == switch_state::On ? "On" : "Off";
	}

	enum class limited_switch : bool { Off, On, MinNum = Off, MaxNum = On };

	enum class switch_bits : bool { None, On, All = On };

	// consecutive values without to_string, MaxNum is the highest value of the underlying type
	enum class level : uint8_t { First = 254, Last = 255, MinNum = First, MaxNum = Last };

	// bits with a gap (1u << 2) and without a name of a bit of All
	enum class bits : uint8_t { None = 0, A = 1u << 0u, B = 1u << 1u, D = 1u << 3u, Unnamed = 1u << 7u, All = 0b1000'1011 };

	[[nodiscard]] constexpr std::string_view to_string(const bits value) noexcept {
			switch (value) {
			case bits::None:	return "None";
			case bits::A:		return "A";
			case bits::B:		return "B";
			case bits::D:		return "D";
			case bits::Unnamed:
			case bits::All:		break;
			}
		return "UNKNOWN";
	}

	// to_string returns std::string (like the ENUM macros)
	enum class owned : uint8_t { X, Y, MinNum = X, MaxNum = Y };

	[[nodiscard]] inline std::string to_string(const owned value) { return value == owned::X ? "X" : "Y"; }

	enum class empty_bits : uint8_t { None = 0, All = 0 };

	// MaxNum lower than MinNum: an empty range
	enum class reversed : uint8_t { MinNum = 2, MaxNum = 1 };

	enum class plain : uint8_t { A, B };

	// other names of MinNum, MaxNum, None and All, given by specializations of the variables of mstd
	enum prefixed : uint8_t { PREFIXA = 3, PREFIXB = 4, PREFIXC = 5 };

	enum prefixed_bits : uint8_t { BITSNone = 0, BITSX = 1, BITSY = 2, BITSXY = 3, BITSZ = 4, BITSAll = 7 };

	[[nodiscard]] constexpr std::string_view to_string(const prefixed_bits value) noexcept {
			switch (value) {
			case BITSX:	   return "X";
			case BITSY:	   return "Y";
			case BITSXY:   return "XY";
			case BITSZ:	   return "Z";
			case BITSNone:
			case BITSAll:  break;
			}
		return "UNKNOWN";
	}

	// only to_string: the values of the type from -128 to 255 are checked
	enum class named : int { Before = -129, Lowest = -128, Zero = 0, Highest = 255, After = 256 };

	[[nodiscard]] constexpr std::string_view to_string(const named value) noexcept {
			switch (value) {
			case named::Before:	 return "Before";
			case named::Lowest:	 return "Lowest";
			case named::Zero:	 return "Zero";
			case named::Highest: return "Highest";
			case named::After:	 return "After";
			}
		return "UNKNOWN";
	}

	enum class named_byte : uint8_t { First, Last = 255 };

	[[nodiscard]] constexpr std::string_view to_string(const named_byte value) noexcept {
		return value == named_byte::First ? "First" : value == named_byte::Last ? "Last" : "UNKNOWN";
	}

	// values with big gaps, given by enum_values
	enum class sparse : int { Low = -1'000'000, High = 1'000'000 };

	// without a fixed underlying type not every value of the range could be checked
	enum unscoped { UnscopedA, UnscopedB };

	[[nodiscard]] constexpr std::string_view to_string(const unscoped value) noexcept { return value == UnscopedA ? "A" : "B"; }

	ENUM_CLASS_FLAGS((macro_bits, uint8_t), Read, Write, (Edit, Read | Write))
	ENUM_CLASS(macro_numbers, (High, 9), (Low, -2), Middle)
} // namespace enums_test_types

template<>
inline constexpr auto mstd::enum_min_num<enums_test_types::prefixed> = enums_test_types::PREFIXA;
template<>
inline constexpr auto mstd::enum_max_num<enums_test_types::prefixed> = enums_test_types::PREFIXB;
template<>
inline constexpr auto mstd::enum_none<enums_test_types::prefixed_bits> = enums_test_types::BITSNone;
template<>
inline constexpr auto mstd::enum_all<enums_test_types::prefixed_bits> = enums_test_types::BITSAll;
template<>
inline constexpr auto mstd::enum_values<enums_test_types::prefixed_bits> =
  std::array { enums_test_types::BITSX, enums_test_types::BITSXY };
template<>
inline constexpr auto mstd::enum_values<enums_test_types::sparse> =
  std::array { enums_test_types::sparse::Low, enums_test_types::sparse::High };

namespace {
	template<class E>
	std::vector<E> values_of() {
		std::vector<E> values;
			for (const auto value : mstd::enum_range<E>) { values.push_back(value); }
		return values;
	}
} // namespace

TEST(enum_range, skips_values_without_name) {
	using enums_test_types::code;
	const std::vector<code> expected { code::Lowest, code::Low, code::High, code::Highest };
	EXPECT_EQ(values_of<code>(), expected);
}

TEST(enum_range, every_value_without_to_string) {
	using enums_test_types::level;
	const std::vector<level> expected { level::First, level::Last };
	EXPECT_EQ(values_of<level>(), expected);
}

TEST(enum_range, bits_of_all_with_name) {
	using enums_test_types::bits;
	const std::vector<bits> expected { bits::A, bits::B, bits::D };
	EXPECT_EQ(values_of<bits>(), expected);
}

TEST(enum_range, to_string_returning_string) {
	using enums_test_types::owned;
	const std::vector<owned> expected { owned::X, owned::Y };
	EXPECT_EQ(values_of<owned>(), expected);
}

TEST(enum_range, other_names_of_min_num_max_num_and_all) {
	using namespace enums_test_types;
	static_assert(mstd::is_enumeration_v<prefixed> && mstd::is_bits_enum_v<prefixed_bits>);
	const std::vector<prefixed> expected { PREFIXA, PREFIXB };
	EXPECT_EQ(values_of<prefixed>(), expected);
	const std::vector<prefixed_bits> expected_bits { BITSX, BITSY, BITSZ };
	EXPECT_EQ(values_of<prefixed_bits>(), expected_bits);
	EXPECT_EQ(to_string(mstd::flags<prefixed_bits>()), "None");
	EXPECT_EQ(to_string(mstd::flags<prefixed_bits>(BITSAll)), "All");
	// a name of many bits: the whole set, a part of a set (known from enum_values)
	EXPECT_EQ(to_string(mstd::flags<prefixed_bits>(BITSXY)), "XY");
	EXPECT_EQ(to_string(mstd::flags<prefixed_bits>(static_cast<uint8_t>(0x83))), "XY | 0x80");
}

TEST(enum_range, default_range_of_enum_with_to_string) {
	using namespace enums_test_types;
	static_assert(mstd::enum_min_num<named> == named::Lowest && mstd::enum_max_num<named> == named::Highest);
	static_assert(mstd::is_enumeration_v<named> && !mstd::is_bits_enum_v<named>);
	const std::vector<named> expected { named::Lowest, named::Zero, named::Highest };
	EXPECT_EQ(values_of<named>(), expected);
	const std::vector<named_byte> expected_bytes { named_byte::First, named_byte::Last };
	EXPECT_EQ(values_of<named_byte>(), expected_bytes);
	static_assert(mstd::enum_size<named>() == 3 && mstd::enum_size<named_byte>() == 2);
	static_assert(!mstd::is_enumeration_v<unscoped>);
}

TEST(enum_range, bool_as_the_underlying_type) {
	using namespace enums_test_types;
	const std::vector<switch_state> expected { switch_state::Off, switch_state::On };
	EXPECT_EQ(values_of<switch_state>(), expected);
	const std::vector<limited_switch> expected_limited { limited_switch::Off, limited_switch::On };
	EXPECT_EQ(values_of<limited_switch>(), expected_limited);
	const std::vector<switch_bits> expected_bits(1, switch_bits::On);
	EXPECT_EQ(values_of<switch_bits>(), expected_bits);
	static_assert(mstd::enum_size<switch_state>() == 2 && mstd::is_bits_enum_v<switch_bits>);
}

TEST(enum_range, values_with_big_gaps) {
	using enums_test_types::sparse;
	static_assert(mstd::enum_size<sparse>() == 2 && mstd::is_enumeration_v<sparse>);
	const std::vector<sparse> expected { sparse::Low, sparse::High };
	EXPECT_EQ(values_of<sparse>(), expected);
}

TEST(enum_range, empty_ranges) {
	EXPECT_TRUE(values_of<enums_test_types::empty_bits>().empty());
	EXPECT_TRUE(values_of<enums_test_types::reversed>().empty());
	EXPECT_EQ(mstd::enum_range<enums_test_types::reversed>.begin(), mstd::enum_range<enums_test_types::reversed>.end());
}

TEST(enum_range, iterator) {
	using enums_test_types::code;
	auto it = mstd::enum_range<code>.begin();
	EXPECT_EQ(*it++, code::Lowest);
	EXPECT_EQ(*it, code::Low);
	EXPECT_EQ(std::distance(mstd::enum_range<code>.begin(), mstd::enum_range<code>.end()), 4);
	EXPECT_EQ(mstd::enum_range_t<code>::iterator(), mstd::enum_range<code>.end());
	EXPECT_NE(mstd::enum_range<code>.begin(), mstd::enum_range<code>.end());
	EXPECT_EQ(mstd::enum_range<code>.begin(), mstd::enum_range<code>.begin());
	EXPECT_NE(mstd::enum_range<code>.begin(), std::next(mstd::enum_range<code>.begin()));
}

TEST(enum_range, constexpr_and_traits) {
	using enums_test_types::bits;
	using enums_test_types::code;
	static_assert(*mstd::enum_range<code>.begin() == code::Lowest);
	static_assert(*std::next(mstd::enum_range<bits>.begin(), 2) == bits::D);
	static_assert(mstd::is_bits_enum_v<bits> && !mstd::is_enumeration_v<bits>);
	static_assert(mstd::is_enumeration_v<code> && !mstd::is_bits_enum_v<code>);
	static_assert(!mstd::is_enumeration_v<enums_test_types::plain> && !mstd::is_bits_enum_v<enums_test_types::plain>);
	static_assert(!mstd::is_bits_enum_v<int>);
	static_assert(
	  std::is_same_v<std::iterator_traits<mstd::enum_range_t<code>::iterator>::iterator_category, std::forward_iterator_tag>
	);
#if _MSTD_HAS_CXX20
	static_assert(std::forward_iterator<mstd::enum_range_t<code>::iterator>);
	static_assert(std::ranges::forward_range<const mstd::enum_range_t<code>>);
#endif
	SUCCEED();
}

// the defaults of the variables are computed at compile time, here the same functions at run time
TEST(enum_properties, defaults_of_every_kind_of_enum) {
	using namespace enums_test_types;
	EXPECT_EQ(mstd::utils::default_enum_all<bits>(), bits::All);
	EXPECT_EQ(mstd::utils::default_enum_none<bits>(), bits::None);
	EXPECT_EQ((mstd::utils::default_enum_limit<code, false>()), code::Lowest);
	EXPECT_EQ((mstd::utils::default_enum_limit<code, true>()), code::Highest);
	EXPECT_EQ((mstd::utils::default_enum_limit<named, false>()), named::Lowest);
	EXPECT_EQ((mstd::utils::default_enum_limit<named, true>()), named::Highest);

	// enums of the macros give their enumerators
	EXPECT_EQ(mstd::utils::default_enum_all<macro_bits>(), macro_bits::All);
	EXPECT_EQ(mstd::utils::default_enum_none<macro_bits>(), macro_bits::None);
	EXPECT_EQ((mstd::utils::default_enum_limit<macro_numbers, false>()), macro_numbers::Low);
	EXPECT_EQ((mstd::utils::default_enum_limit<macro_numbers, true>()), macro_numbers::High);
	const std::array expected { macro_numbers::Low, macro_numbers::Middle, macro_numbers::High };
	EXPECT_EQ(mstd::utils::default_enum_values<macro_numbers>(), expected);
	EXPECT_EQ(mstd::utils::default_enum_items<macro_numbers>()[1].text, "Low");
	EXPECT_EQ(mstd::utils::enum_min_value(3, 1, 2), 1);
	EXPECT_EQ(mstd::utils::enum_max_value(1, 3, 2), 3);
	// different types
	EXPECT_EQ(mstd::utils::enum_min_value(1u, -1, 0x1'0000'0000ll), -1);
	EXPECT_EQ(mstd::utils::enum_max_value(1u, -1, 0x1'0000'0000ll), 0x1'0000'0000ll);

	// not known properties
	static_assert(!mstd::utils::enum_known_v<decltype(mstd::utils::default_enum_all<code>())>);
	static_assert(!mstd::utils::enum_known_v<decltype(mstd::utils::default_enum_none<code>())>);
	static_assert(!mstd::utils::enum_known_v<decltype(mstd::utils::default_enum_values<code>())>);
	static_assert(!mstd::utils::enum_known_v<decltype(mstd::utils::default_enum_items<code>())>);
	static_assert(!mstd::utils::enum_known_v<decltype(mstd::utils::default_enum_limit<plain, true>())>);
}
