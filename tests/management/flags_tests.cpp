#include <gtest/gtest.h>
#include <mstd/flags.hpp>
#include <pch.hpp>

#include <limits>
#include <sstream>
#include <string_view>

enum class TestEnum : uint8_t {
	None = 0,
	Bit1 = 1u << 0u, // 1
	Bit2 = 1u << 1u, // 2
	Bit3 = 1u << 2u, // 4
	All	 = 0xFF
};

using Flags = mstd::flags<TestEnum>;

class flags_test : public ::testing::Test {
protected:
	Flags f1 { TestEnum::Bit1 };
	Flags f2 { TestEnum::Bit2 };
	Flags f12 { 3 }; // Bit1 | Bit2
};

TEST_F(flags_test, default_constructor_initializes_to_zero) {
	constexpr Flags empty;
	EXPECT_EQ(empty.value(), 0);
	EXPECT_FALSE(empty);
}

TEST_F(flags_test, constructor_from_enum) {
	constexpr Flags f(TestEnum::Bit3);
	EXPECT_EQ(f.value(), 4);
}

TEST_F(flags_test, explicit_constructor_from_value) {
	constexpr Flags f(5); // Bit1 | Bit3
	EXPECT_EQ(f.value(), 5);
}

TEST_F(flags_test, boolean_operators) {
	constexpr Flags empty;
	EXPECT_TRUE(f1);
	EXPECT_FALSE(empty);
	EXPECT_TRUE(!empty);
	EXPECT_FALSE(!f1);
}

TEST_F(flags_test, equality_operators) {
	EXPECT_EQ(f1, Flags(TestEnum::Bit1));
	EXPECT_NE(f1, f2);
	EXPECT_NE(f1, Flags());
}

TEST_F(flags_test, contains_logic) {
	using mstd::operator|;
	constexpr Flags complex = TestEnum::Bit1 | TestEnum::Bit2;

	EXPECT_TRUE(complex.contains(TestEnum::Bit1));
	EXPECT_TRUE(complex.contains(TestEnum::Bit2));
	EXPECT_TRUE(complex.contains(complex));

	EXPECT_FALSE(complex.contains(TestEnum::Bit3));
	EXPECT_FALSE(f1.contains(TestEnum::Bit1 | TestEnum::Bit2));
}

TEST_F(flags_test, bitwise_or) {
	const auto combined = f1 | f2;
	EXPECT_EQ(combined.value(), 3);

	Flags f;
	f |= TestEnum::Bit3;
	EXPECT_EQ(f.value(), 4);
}

TEST_F(flags_test, bitwise_and) {
	Flags complex(7); // 1 | 2 | 4
	const auto result = complex & f1;
	EXPECT_EQ(result.value(), 1);

	complex &= f2;
	EXPECT_EQ(complex.value(), 2);
}

TEST_F(flags_test, bitwise_xor) {
	Flags mask(3);				   // Bit1 | Bit2
	const auto result = mask ^ f1; // Bit2
	EXPECT_EQ(result.value(), 2);

	mask ^= mask;
	EXPECT_EQ(mask.value(), 0);
}

TEST_F(flags_test, bitwise_not_with_limits) {
	constexpr Flags val(TestEnum::Bit1); // 0000 0001
	const auto inverted = ~val;			 // 1111 1110 (254)

	EXPECT_EQ(inverted.value(), 0xFE);
	EXPECT_EQ(inverted.value(), static_cast<unsigned>(std::numeric_limits<uint8_t>::max()) ^ 0x01u);
}

TEST(flags_global, friend_operator_or_between_enums) {
	using mstd::operator|;
	// [[nodiscard]] friend flags operator|(const bits_type bit, const bits_type other_bit)
	auto result = TestEnum::Bit1 | TestEnum::Bit3;

	static_assert(std::is_same_v<decltype(result), Flags>, "Should return flags object");
	EXPECT_EQ(result.value(), 5);
	EXPECT_TRUE(result.contains(TestEnum::Bit1));
	EXPECT_TRUE(result.contains(TestEnum::Bit3));
}

TEST_F(flags_test, assignment_from_enum) {
	Flags f;
	f = TestEnum::Bit2;
	EXPECT_EQ(f.value(), 2);
}

TEST(flags_constexpr, is_compile_time_ready) {
	constexpr Flags cf = TestEnum::Bit1;
	constexpr auto val = cf.value();
	constexpr bool has = cf.contains(TestEnum::Bit1);

	static_assert(val == 1, "Constexpr value failed");
	static_assert(has, "Constexpr contains failed");
}

template<class T, class = void>
struct has_or_operator : std::false_type {};

template<class T>
struct has_or_operator<T, std::void_t<decltype(mstd::operator|(std::declval<T>(), std::declval<T>()))>> : std::true_type {};

TEST(flags_global, or_operator_only_for_enums) {
	static_assert(has_or_operator<TestEnum>::value);
	static_assert(!has_or_operator<std::string>::value);
	constexpr Flags all = ~Flags(TestEnum::None);
	static_assert(all.value() == 0xFF && all.contains(TestEnum::Bit3));
}

namespace {
	enum class signed_bits : int32_t { None = 0, Low = 1, High = std::numeric_limits<int32_t>::min(), All = High + 1 };
} // namespace

TEST(flags_global, complement) {
	// also the highest bit of a signed type
	constexpr mstd::flags<signed_bits> low = signed_bits::Low;
	static_assert((~low).contains(signed_bits::High) && !(~low).contains(signed_bits::Low));
	static_assert(~~low == low && (~low & signed_bits::All) == signed_bits::High);
	// bits without a name are set too
	constexpr Flags bit = TestEnum::Bit1;
	static_assert((~bit).value() == 0xFE && (~bit & TestEnum::All).value() == 0xFE);
}

namespace flags_names {
	enum class access : uint8_t { None = 0, Read = 1u << 0u, Write = 1u << 1u, Exec = 1u << 3u, All = 0b1011 };

	[[nodiscard]] constexpr std::string_view to_string(const access value) noexcept {
			switch (value) {
			case access::None:	return "None";
			case access::Read:	return "Read";
			case access::Write: return "Write";
			case access::Exec:	return "Exec";
			case access::All:	break;
			}
		return "UNKNOWN";
	}

	MSTD_FLAGS_OPERATORS(access)

	// without to_string and without None
	enum class raw : uint16_t { Low = 1u << 0u, High = 1u << 15u, All = Low | High };

	// to_string returns std::string (like the ENUM macros)
	enum class owned : uint8_t { Bit = 1, All = Bit };

	[[nodiscard]] inline std::string to_string(const owned value) { return value == owned::Bit ? "Bit" : "UNKNOWN"; }

	// All has its own name
	enum class named_all : uint8_t { A = 1, B = 2, All = 3 };

	[[nodiscard]] constexpr std::string_view to_string(const named_all value) noexcept {
			switch (value) {
			case named_all::A:	 return "A";
			case named_all::B:	 return "B";
			case named_all::All: return "Everything";
			}
		return "UNKNOWN";
	}
} // namespace flags_names

TEST(flags_to_string, names_of_bits_joined) {
	using flags_names::access;
	EXPECT_EQ(to_string(access::Read | access::Exec), "Read | Exec");
	EXPECT_EQ(to_string(mstd::flags<access>(access::Write)), "Write");
}

TEST(flags_to_string, bits_without_name_in_hexadecimal) {
	using flags_names::access;
	const mstd::flags<access> value = access::Read | mstd::flags<access>(static_cast<uint8_t>(0x40));
	EXPECT_EQ(to_string(value), "Read | 0x40");
	EXPECT_EQ(to_string(mstd::flags<access>(static_cast<uint8_t>(0xC4))), "0x4 | 0x40 | 0x80");
}

TEST(flags_to_string, enum_without_to_string_in_hexadecimal) {
	using flags_names::raw;
	EXPECT_EQ(to_string(mstd::flags<raw>(raw::Low) | raw::High), "All");
	EXPECT_EQ(to_string(mstd::flags<raw>(raw::High)), "0x8000");
}

TEST(flags_to_string, every_bit_is_all) {
	using flags_names::access;
	EXPECT_EQ(to_string(access::Read | access::Write | access::Exec), "All");
	EXPECT_EQ(to_string(mstd::flags<TestEnum>(TestEnum::All)), "All");
	EXPECT_EQ(to_string(mstd::flags<flags_names::named_all>(flags_names::named_all::All)), "Everything");
	EXPECT_EQ(to_string(mstd::flags<flags_names::named_all>(static_cast<uint8_t>(0x41))), "A | 0x40");
	EXPECT_EQ(to_string(mstd::flags<flags_names::named_all>()), "0x0");
}

TEST(flags_to_string, empty_set_is_none_or_zero) {
	EXPECT_EQ(to_string(mstd::flags<flags_names::access>()), "None");
	EXPECT_EQ(to_string(mstd::flags<flags_names::raw>()), "0x0");
	EXPECT_EQ(to_string(mstd::flags<TestEnum>()), "None"); // None without to_string
}

TEST(flags_to_string, to_string_returning_string) {
	EXPECT_EQ(to_string(mstd::flags<flags_names::owned>(flags_names::owned::Bit)), "Bit");
}

TEST(flags_to_string, stream_and_fmt) {
	using flags_names::access;
	const mstd::flags<access> value = access::Read | access::Write;
	std::ostringstream stream;
	stream << value;
	EXPECT_EQ(stream.str(), "Read | Write");
	EXPECT_EQ(fmt::format("[{:>14}]", value), "[  Read | Write]");
}

TEST(flags_global, operators_macro) {
	using flags_names::access;
	constexpr mstd::flags<access> read_write = access::Read | access::Write;
	static_assert(read_write.value() == 3);
	static_assert((access::Read & access::Write).value() == 0);
	static_assert((access::Read ^ access::Read).value() == 0);
	static_assert((~access::Read).contains(access::Write));

	const access read  = access::Read;
	const access write = access::Write;
	EXPECT_EQ((read | write).value(), 3);
	EXPECT_EQ((read & write).value(), 0);
	EXPECT_EQ((read ^ write).value(), 3);
	EXPECT_FALSE((~read).contains(read));
}

TEST(flags_global, operator_bool_is_explicit) {
	// regression: an implicit operator bool made int raw = flags; equal 1 and flags == 1 true for every non-empty set
	static_assert(!std::is_convertible_v<Flags, bool>);
	static_assert(!std::is_convertible_v<Flags, int>);
	static_assert(std::is_constructible_v<bool, Flags>);
	const Flags value = Flags(TestEnum::Bit2) | TestEnum::Bit3;
	EXPECT_TRUE(static_cast<bool>(value));
	EXPECT_FALSE(!value);
}
