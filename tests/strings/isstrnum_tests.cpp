#include <gtest/gtest.h>
#include <mstd/isstrnum.hpp>
#include <pch.hpp>

namespace mstd::test {
	TEST(str_validator, is_hex) {
		EXPECT_TRUE(isstrhex("0x1234567890ABCDEF"));
		EXPECT_TRUE(isstrhex("0xabcdef"));
		EXPECT_TRUE(isstrhex("0x0"));

		EXPECT_FALSE(isstrhex("123"));
		EXPECT_FALSE(isstrhex("0x"));
		EXPECT_FALSE(isstrhex("0xG"));
		EXPECT_FALSE(isstrhex("0X123"));
	}

	TEST(str_validator, is_octal) {
		EXPECT_TRUE(isstroct("0c01234567"));
		EXPECT_TRUE(isstroct("0c77"));

		EXPECT_FALSE(isstroct("0c8"));
		EXPECT_FALSE(isstroct("0123"));
		EXPECT_FALSE(isstroct("0c"));
	}

	TEST(str_validator, is_binary) {
		EXPECT_TRUE(isstrbin("0b101010"));
		EXPECT_TRUE(isstrbin("0b0"));

		EXPECT_FALSE(isstrbin("0b12"));
		EXPECT_FALSE(isstrbin("0b"));
	}

	TEST(str_validator, is_integer) {
		EXPECT_TRUE(isstrnum("12345"));
		EXPECT_TRUE(isstrnum("-500"));
		EXPECT_TRUE(isstrnum("++--10"));
		EXPECT_TRUE(isstrnum("0x1A"));
		EXPECT_TRUE(isstrnum("0b101"));
		EXPECT_TRUE(isstrnum("0c17"));

		EXPECT_FALSE(isstrnum(""));
		EXPECT_FALSE(isstrnum("-"));
		EXPECT_FALSE(isstrnum("12.3"));
		EXPECT_FALSE(isstrnum("123a"));
	}

	TEST(str_validator, is_unsigned_integer) {
		EXPECT_TRUE(isstrunum("123"));
		EXPECT_TRUE(isstrunum("+++42"));
		EXPECT_TRUE(isstrunum("0xFF"));

		EXPECT_FALSE(isstrunum("-123"));
		EXPECT_FALSE(isstrunum("+"));
	}

	TEST(str_validator, is_floating_point) {
		EXPECT_TRUE(isstrfp("123.45"));
		EXPECT_TRUE(isstrfp("-0.001"));
		EXPECT_TRUE(isstrfp("---10.0"));
		EXPECT_TRUE(isstrfp("100"));
		EXPECT_FALSE(isstrfp("+5."));

		EXPECT_TRUE(isstrfp("5.0"));
		EXPECT_FALSE(isstrfp("5."));
		EXPECT_TRUE(isstrfp(".5"));
		EXPECT_FALSE(isstrfp("12.34.56"));
	}

	// characters just before and after every range of digits, prefixes without digits and signs without a number
	TEST(str_validator, characters_around_digits) {
			for (const std::string_view text : { "0x/", "0x:", "0x`", "0xg", "0x@", "0xG", "1xA", "0bA", "0x" }) {
				EXPECT_FALSE(isstrhex(text)) << text;
			}
			for (const std::string_view text : { "0c/", "0c8", "1c7", "0x7", "0c" }) { EXPECT_FALSE(isstroct(text)) << text; }
			for (const std::string_view text : { "0b/", "0b2", "1b1", "0c1", "0b" }) { EXPECT_FALSE(isstrbin(text)) << text; }
			for (const std::string_view text : { "", "+", "-", "+-", "1/", "1:", "0b2", "0c8", "0xg", "0z1" }) {
				EXPECT_FALSE(isstrnum(text)) << text;
			}
			for (const std::string_view text : { "012", "0", "0b1", "0c7", "0xF", "+-1" }) {
				EXPECT_TRUE(isstrnum(text)) << text;
			}
			for (const std::string_view text : { "", "+", "++", "-1", "1/", "1:", "0b2", "0c8", "0xg", "0z1" }) {
				EXPECT_FALSE(isstrunum(text)) << text;
			}
			for (const std::string_view text : { "012", "0", "0b1", "0c7", "0xF", "++1" }) {
				EXPECT_TRUE(isstrunum(text)) << text;
			}
			for (const std::string_view text : { "", "+", "-", "1.", "1/", "1:", "1.5:", "1.5/", "1.5.", "a" }) {
				EXPECT_FALSE(isstrfp(text)) << text;
			}
			for (const std::string_view text : { "1", "+1.25", "-.5", "0.0" }) { EXPECT_TRUE(isstrfp(text)) << text; }
	}
} // namespace mstd::test
