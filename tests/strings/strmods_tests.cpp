#include <gtest/gtest.h>
#include <mstd/strmods.hpp>
#include <pch.hpp>

namespace mstd::test {
	TEST(string_modify, trim_basic) {
		EXPECT_EQ(trim("  hello  "), "hello");
		EXPECT_EQ(trim("\t\n world \r"), "world");
	}

	TEST(string_modify, trim_no_spaces) { EXPECT_EQ(trim("no_spaces"), "no_spaces"); }

	TEST(string_modify, trim_empty_or_only_spaces) {
		EXPECT_EQ(trim("   "), "");
		EXPECT_EQ(trim(""), "");
	}

	TEST(string_modify, trim_only_start_or_end) {
		EXPECT_EQ(trim("left"), "left");
		EXPECT_EQ(trim("  left"), "left");
		EXPECT_EQ(trim("right  "), "right");
	}
} // namespace mstd::test
