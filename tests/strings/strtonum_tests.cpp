#include <gtest/gtest.h>
#include <limits>
#include <mstd/strtonum.hpp>
#include <pch.hpp>

namespace mstd::test {
	TEST(str_num, hexadecimal_parsing) {
		int32_t val = 0;
		EXPECT_TRUE(strtonum("0x1F", val));
		EXPECT_EQ(val, 31);

		uint16_t uval = 0;
		EXPECT_TRUE(strtounum("0xFFFF", uval));
		EXPECT_EQ(uval, 65'535);
		EXPECT_FALSE(strtounum("0x10000", uval));
		EXPECT_EQ(uval, 65'535);

		EXPECT_TRUE(strtonum("0xabc", val));
		EXPECT_EQ(val, 2748);
	}

	TEST(str_num, octal_parsing) {
		int32_t val = 0;
		EXPECT_TRUE(strtonum("0c10", val));
		EXPECT_EQ(val, 8);

		EXPECT_TRUE(strtonum("0c77", val));
		EXPECT_EQ(val, 63);
	}

	TEST(str_num, binary_parsing) {
		uint8_t val = 0;
		EXPECT_TRUE(strtounum("0b1010", val));
		EXPECT_EQ(val, 10);

		EXPECT_TRUE(strtounum("0b11111111", val));
		EXPECT_EQ(val, 255);
	}

	TEST(str_num, decimal_with_signs) {
		int32_t val = 0;
		EXPECT_TRUE(strtonum("--10", val));
		EXPECT_EQ(val, 10);

		EXPECT_TRUE(strtonum("-+-5", val));
		EXPECT_EQ(val, 5);

		EXPECT_TRUE(strtonum("---5", val));
		EXPECT_EQ(val, -5);
	}

	TEST(str_num, overflow_protection) {
		uint8_t val = 0;
		EXPECT_FALSE(strtounum("256", val));
		EXPECT_FALSE(strtounum("0b100000000", val));

		int8_t sval = 0;
		EXPECT_FALSE(strtonum("0xFF", sval));
	}

	TEST(str_fp, basic_float_parsing) {
		double val = 0.0;
		EXPECT_TRUE(strtofp("123.45", val));
		EXPECT_NEAR(val, 123.45, 0.0001);

		float fval = 0.0f;
		EXPECT_TRUE(strtofp("-0.001", fval));
		EXPECT_NEAR(fval, -0.001f, 0.000001f);
	}

	TEST(str_fp, multiple_signs_float) {
		double val = 0.0;
		EXPECT_TRUE(strtofp("--1.5", val));
		EXPECT_EQ(val, 1.5);
	}

	TEST(str_fp, invalid_formats) {
		double val	 = 0.0;
		int32_t ival = 0;

		EXPECT_FALSE(strtofp(".", val));
		EXPECT_FALSE(strtonum("0x", ival));
		EXPECT_FALSE(strtonum("abc", ival));
		EXPECT_FALSE(strtonum("", ival));
	}

	TEST(str_num, limits_of_types) {
		uint32_t u32 = 0;
		EXPECT_TRUE(strtounum("0xFFFFFFFF", u32));
		EXPECT_EQ(u32, 0xFFFF'FFFFu);
		EXPECT_FALSE(strtounum("0x100000000", u32));
		EXPECT_TRUE(strtounum("0c37777777777", u32));
		EXPECT_EQ(u32, 0xFFFF'FFFFu);
		EXPECT_FALSE(strtounum("-1", u32));

		int8_t i8 = 0;
		EXPECT_TRUE(strtonum("-128", i8));
		EXPECT_EQ(i8, -128);
		EXPECT_TRUE(strtonum("127", i8));
		EXPECT_EQ(i8, 127);
		EXPECT_FALSE(strtonum("128", i8));
		EXPECT_FALSE(strtonum("-129", i8));
		EXPECT_TRUE(strtonum("0x7F", i8));
		EXPECT_EQ(i8, 127);

		int64_t i64 = 0;
		EXPECT_TRUE(strtonum("-9223372036854775808", i64));
		EXPECT_EQ(i64, std::numeric_limits<int64_t>::min());
		EXPECT_FALSE(strtonum("9223372036854775808", i64));
	}

	TEST(str_fp, fraction_only_and_invalid) {
		double val = 0.0;
		EXPECT_TRUE(strtofp(".5", val));
		EXPECT_DOUBLE_EQ(val, 0.5);
		EXPECT_TRUE(strtofp("-+-42", val));
		EXPECT_DOUBLE_EQ(val, 42.0);
		EXPECT_FALSE(strtofp("5.", val));
		EXPECT_FALSE(strtofp("1.2.3", val));
		EXPECT_FALSE(strtofp("1e5", val));
		EXPECT_DOUBLE_EQ(val, 42.0); // value is not changed on failure
#if _MSTD_HAS_CXX20
		static_assert([] {
			int num = 0;
			return strtonum("-0x10", num) == false && strtonum("-16", num) && num == -16;
		}());
#endif
	}

	// characters just before and after every range of digits, wrong prefixes and limits (value and result unchanged)
	TEST(str_num, characters_around_digits) {
		uint32_t number = 77;
			for (const std::string_view text :
			  { "", "+", "-1", "1/", "1:", "1@", "1[", "1`", "1{", "0x", "0xg", "0c8", "0b2", "0z1" }) {
				EXPECT_FALSE(strtounum(text, number)) << text;
				EXPECT_EQ(number, 77u) << text;
			}
			for (const std::string_view text : { "1x1", "0b1", "0", "0xG" }) { EXPECT_FALSE(strxtonum(text, number)) << text; }
			for (const std::string_view text : { "0x100000000", "4294967296", "42949672950" }) {
				EXPECT_FALSE(strtounum(text, number)) << text;
			}
		EXPECT_EQ(number, 77u);
		EXPECT_TRUE(strtounum("++012", number));
		EXPECT_EQ(number, 12u);
		EXPECT_TRUE(strxtonum("0xfF", number));
		EXPECT_EQ(number, 255u);

		int32_t signed_number = 77;
			for (const std::string_view text :
			  { "", "-", "+-", "-1:", "-2147483649", "2147483648", "99999999999", "0b", "0b2", "0c9", "0xx", "0z1" }) {
				EXPECT_FALSE(strtonum(text, signed_number)) << text;
			}
		EXPECT_EQ(signed_number, 77);
		EXPECT_TRUE(strtonum("-2147483648", signed_number));
		EXPECT_EQ(signed_number, std::numeric_limits<int32_t>::min());
		EXPECT_TRUE(strtonum("0c17", signed_number));
		EXPECT_EQ(signed_number, 15);
	}

	TEST(str_fp, characters_around_digits) {
		float number = 77.f;
			for (const std::string_view text : { "", "+", "-", "1.", "1/", "1:", "1.5:", "1.5/", "a" }) {
				EXPECT_FALSE(strtofp(text, number)) << text;
			}
		EXPECT_FLOAT_NEAR(number, 77.f);
		EXPECT_TRUE(strtofp("-+1.25", number));
		EXPECT_FLOAT_NEAR(number, -1.25f);
		EXPECT_TRUE(strtofp("0.5", number));
		EXPECT_FLOAT_NEAR(number, 0.5f);
		EXPECT_TRUE(strtofp("12", number));
		EXPECT_FLOAT_NEAR(number, 12.f);
	}
} // namespace mstd::test
