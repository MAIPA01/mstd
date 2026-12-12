#include <gtest/gtest.h>
#include <limits>
#include <mstd/strtonum.hpp>
#include <pch.hpp>

namespace mstd::test {
	TEST(StrNumTest, HexadecimalParsing) {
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

	TEST(StrNumTest, OctalParsing) {
		int32_t val = 0;
		EXPECT_TRUE(strtonum("0c10", val));
		EXPECT_EQ(val, 8);

		EXPECT_TRUE(strtonum("0c77", val));
		EXPECT_EQ(val, 63);
	}

	TEST(StrNumTest, BinaryParsing) {
		uint8_t val = 0;
		EXPECT_TRUE(strtounum("0b1010", val));
		EXPECT_EQ(val, 10);

		EXPECT_TRUE(strtounum("0b11111111", val));
		EXPECT_EQ(val, 255);
	}

	TEST(StrNumTest, DecimalWithSigns) {
		int32_t val = 0;
		EXPECT_TRUE(strtonum("--10", val));
		EXPECT_EQ(val, 10);

		EXPECT_TRUE(strtonum("-+-5", val));
		EXPECT_EQ(val, 5);

		EXPECT_TRUE(strtonum("---5", val));
		EXPECT_EQ(val, -5);
	}

	TEST(StrNumTest, OverflowProtection) {
		uint8_t val = 0;
		EXPECT_FALSE(strtounum("256", val));
		EXPECT_FALSE(strtounum("0b100000000", val));

		int8_t sval = 0;
		EXPECT_FALSE(strtonum("0xFF", sval));
	}

	TEST(StrFPTest, BasicFloatParsing) {
		double val = 0.0;
		EXPECT_TRUE(strtofp("123.45", val));
		EXPECT_NEAR(val, 123.45, 0.0001);

		float fval = 0.0f;
		EXPECT_TRUE(strtofp("-0.001", fval));
		EXPECT_NEAR(fval, -0.001f, 0.000001f);
	}

	TEST(StrFPTest, MultipleSignsFloat) {
		double val = 0.0;
		EXPECT_TRUE(strtofp("--1.5", val));
		EXPECT_EQ(val, 1.5);
	}

	TEST(StrFPTest, InvalidFormats) {
		double val	 = 0.0;
		int32_t ival = 0;

		EXPECT_FALSE(strtofp(".", val));
		EXPECT_FALSE(strtonum("0x", ival));
		EXPECT_FALSE(strtonum("abc", ival));
		EXPECT_FALSE(strtonum("", ival));
	}

	TEST(StrNumTest, LimitsOfTypes) {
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

	TEST(StrFPTest, FractionOnlyAndInvalid) {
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
} // namespace mstd::test