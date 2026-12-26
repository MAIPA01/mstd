#include <gtest/gtest.h>
#include <mstd/enum_reflection.hpp>
#include <mstd/flags.hpp>
#include <pch.hpp>

// only with the reflection of C++26 (preset linux-gcc-reflection: GCC 16 with -freflection)
#if _MSTD_HAS_REFLECTION
#include <string_view>
#include <vector>

namespace enum_reflection_types {
	// without to_string, All, MinNum and MaxNum, with a gap and two enumerators of the same value
	enum class color : int8_t { Red = 3, Green = -1, Blue = 7, Default = Green };

	// bits without to_string, with a combination
	enum class rights : uint8_t { None = 0, Read = 1, Write = 2, Edit = Read | Write, Run = 4, All = 7 };

	enum class access : uint8_t { None = 0, Read = 1, Write = 2, All = 3 };

	[[nodiscard]] constexpr std::string_view to_string(const access) noexcept { return "own"; }
} // namespace enum_reflection_types

TEST(enum_reflection, names_of_any_enum) {
	using enum_reflection_types::color;
	static_assert(mstd::to_string(color::Blue) == "Blue");
	EXPECT_EQ(mstd::to_string(color::Default), "Green"); // the first enumerator with the value
	EXPECT_EQ(mstd::to_string(static_cast<color>(5)), "UNKNOWN");
	// to_string of the enum is chosen by an unqualified call
	EXPECT_EQ(to_string(enum_reflection_types::access::Read), "own");
	EXPECT_EQ(mstd::to_string(enum_reflection_types::access::Read), "Read");
}

TEST(enum_reflection, values_from_the_lowest) {
	using enum_reflection_types::color;
	static_assert(mstd::enum_values<color>.size() == 3);
	const std::vector<color> expected { color::Green, color::Red, color::Blue };
	EXPECT_EQ(std::vector<color>(mstd::enum_values<color>.begin(), mstd::enum_values<color>.end()), expected);
}

TEST(enum_reflection, enum_range_without_all_min_and_max) {
	using enum_reflection_types::color;
	std::vector<color> values;
		for (const auto value : mstd::enum_range<color>) { values.push_back(value); }
	const std::vector<color> expected { color::Green, color::Red, color::Blue };
	EXPECT_EQ(values, expected);
	// enums of bits still go over the bits of All
	int bits = 0;
		for (const auto bit : mstd::enum_range<enum_reflection_types::access>) { bits += static_cast<int>(bit); }
	EXPECT_EQ(bits, 3);
}

TEST(enum_reflection, names_in_flags) {
	using enum_reflection_types::rights;
	EXPECT_EQ(to_string(mstd::flags<rights>(rights::Read) | rights::Run), "Read | Run");
	EXPECT_EQ(to_string(mstd::flags<rights>(static_cast<uint8_t>(0x43))), "Edit | 0x40");
	EXPECT_EQ(to_string(mstd::flags<rights>()), "None");
	EXPECT_EQ(to_string(mstd::flags<rights>(rights::All)), "All");
}
#endif
