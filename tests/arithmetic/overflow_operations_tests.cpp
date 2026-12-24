#include <gtest/gtest.h>
#include <cstdint>
#include <limits>
#include <mstd/overflow_operations.hpp>
#include <pch.hpp>

namespace mstd::test {
	TEST(overflow_operations, all) {
		uint8_t a = 2;
		uint8_t b = 3;
		uint8_t c = 0;

		// add
		ASSERT_FALSE(mstd::add_overflow(a, b, c));
		a = 255;
		ASSERT_TRUE(mstd::add_overflow(a, b, c));

		// mul
		b = 1;
		ASSERT_FALSE(mstd::mul_overflow(a, b, c));
		b = 2;
		ASSERT_TRUE(mstd::mul_overflow(a, b, c));

		// sub
		ASSERT_FALSE(mstd::sub_overflow(a, b, c));
		a = 0;
		ASSERT_TRUE(mstd::sub_overflow(a, b, c));

		// div
		int8_t ai = -128;
		int8_t bi = 1;
		int8_t ci = 0;
		ASSERT_FALSE(mstd::div_overflow(ai, bi, ci));
		bi = -1;
		ASSERT_TRUE(mstd::div_overflow(ai, bi, ci));
	}

	TEST(overflow_operations, mixed_signs_and_types) {
		int8_t s8			 = 0;
		uint8_t u8			 = 0;
		int64_t s64			 = 0;
		uint64_t u64		 = 0;
		constexpr auto max64 = std::numeric_limits<int64_t>::max();

		EXPECT_FALSE(mstd::mul_overflow(-5, 3, s8)); // negative factor
		EXPECT_EQ(s8, -15);
		EXPECT_TRUE(mstd::mul_overflow(-50, 3, s8));
		EXPECT_FALSE(mstd::mul_overflow(-16, 8, s8)); // exactly min
		EXPECT_EQ(s8, -128);
		EXPECT_FALSE(mstd::add_overflow(300, -100, u8)); // result fits even if argument does not
		EXPECT_EQ(u8, 200);
		EXPECT_TRUE(mstd::sub_overflow(1u, 2u, u8));
		EXPECT_FALSE(mstd::sub_overflow(1, 2, s8));
		EXPECT_EQ(s8, -1);
		EXPECT_TRUE(mstd::add_overflow(max64, 1, s64));
		EXPECT_FALSE(mstd::add_overflow(max64, 1, u64));
		EXPECT_EQ(u64, uint64_t(max64) + 1u);
		EXPECT_TRUE(mstd::mul_overflow(std::numeric_limits<uint64_t>::max(), 2u, u64));
		EXPECT_FALSE(mstd::div_overflow(-128, 2, s8));
		EXPECT_EQ(s8, -64);

		// the result of a division by zero does not fit in any type
		EXPECT_TRUE(mstd::div_overflow(5, 0, s8));
		EXPECT_EQ(s8, std::numeric_limits<int8_t>::max());
		EXPECT_TRUE(mstd::div_overflow(-5, 0, s8));
		EXPECT_EQ(s8, std::numeric_limits<int8_t>::min());

		// volatile: the overflowing constant is not folded (MSVC C4756)
		const volatile float max_float = std::numeric_limits<float>::max();
		float f						   = 0.f;
		EXPECT_TRUE(mstd::mul_overflow(max_float, 2.f, f));
		EXPECT_FALSE(mstd::add_overflow(1.5f, 2.5, f));
		EXPECT_FLOAT_NEAR(f, 4.f);

		// the result may be one of the operands
		uint16_t res = 0xFFF;
		EXPECT_FALSE(mstd::mul_overflow(res, 16u, res));
		EXPECT_FALSE(mstd::add_overflow(res, 15u, res));
		EXPECT_EQ(res, 0xFFFF);
		EXPECT_TRUE(mstd::add_overflow(res, 1u, res));

		static_assert([] {
			uint8_t out = 0;
			return mstd::add_overflow(200, 55, out) == false && out == 255 && mstd::add_overflow(200, 56, out);
		}());
	}

	// bool has no compiler builtins: exact arithmetic on signs and magnitudes
	TEST(overflow_operations, bool_operands) {
		int64_t s64				 = 0;
		uint8_t u8				 = 0;
		constexpr int64_t min64	 = std::numeric_limits<int64_t>::min();
		constexpr int64_t max64	 = std::numeric_limits<int64_t>::max();
		constexpr uint64_t max_u = std::numeric_limits<uint64_t>::max();

		EXPECT_FALSE(mstd::add_overflow(max64 - 1, true, s64));
		EXPECT_EQ(s64, max64);
		EXPECT_TRUE(mstd::add_overflow(max64, true, s64));
		EXPECT_FALSE(mstd::sub_overflow(min64 + 1, true, s64));
		EXPECT_EQ(s64, min64);
		EXPECT_TRUE(mstd::sub_overflow(min64, true, s64));
		EXPECT_FALSE(mstd::add_overflow(int64_t { -5 }, true, s64)); // other signs
		EXPECT_EQ(s64, -4);
		EXPECT_FALSE(mstd::sub_overflow(int64_t { 0 }, false, s64)); // negated zero
		EXPECT_EQ(s64, 0);

		EXPECT_FALSE(mstd::sub_overflow(uint8_t { 1 }, true, u8));
		EXPECT_EQ(u8, 0);
		EXPECT_TRUE(mstd::sub_overflow(uint8_t { 0 }, true, u8)); // negative
		EXPECT_FALSE(mstd::sub_overflow(uint8_t { 0 }, false, u8));
		EXPECT_TRUE(mstd::add_overflow(uint8_t { 255 }, true, u8));
		uint64_t u64 = 0;
		EXPECT_TRUE(mstd::add_overflow(max_u, true, u64)); // the magnitude overflows

		bool flag = false;
		EXPECT_FALSE(mstd::mul_overflow(true, true, flag));
		EXPECT_TRUE(flag);
		EXPECT_TRUE(mstd::add_overflow(true, true, flag));
		EXPECT_FALSE(mstd::mul_overflow(max_u, true, u64));
		EXPECT_EQ(u64, max_u);
		EXPECT_FALSE(mstd::mul_overflow(uint64_t { 0 }, true, u64));
		EXPECT_EQ(u64, 0u);
	}

	TEST(overflow_operations, floating_point_range) {
		const volatile double big = 1e300;
		float f					  = 0.f;
		EXPECT_TRUE(mstd::add_overflow(static_cast<double>(big), 0., f));
		EXPECT_TRUE(mstd::sub_overflow(0., static_cast<double>(big), f)); // below the lowest value
		EXPECT_FALSE(mstd::add_overflow(1.5, 2., f));
		EXPECT_FLOAT_NEAR(f, 3.5f);
	}

	TEST(overflow_regression, not_a_number_does_not_fit_in_an_integer) {
		const double nan = std::numeric_limits<double>::quiet_NaN();
		int result		 = 5;
		EXPECT_TRUE(add_overflow(nan, 1., result));
		EXPECT_EQ(result, 0);
		double number = 0.;
		EXPECT_FALSE(add_overflow(nan, 1., number)); // it fits in a floating point
		EXPECT_NE(number, number);
	}

	TEST(overflow_regression, result_of_an_overflow) {
		// clamped for floating point operands
		int integer = 5;
		EXPECT_TRUE(add_overflow(1e300, 1., integer));
		EXPECT_EQ(integer, std::numeric_limits<int>::max());
		EXPECT_TRUE(mul_overflow(-1e300, 2., integer));
		EXPECT_EQ(integer, std::numeric_limits<int>::lowest());
		// 2^63 is one more than the highest value
		int64_t wide = 0;
		EXPECT_TRUE(add_overflow(9223372036854775808., 0., wide));
		EXPECT_EQ(wide, std::numeric_limits<int64_t>::max());
		EXPECT_FALSE(add_overflow(-9223372036854775808., 0., wide));
		EXPECT_EQ(wide, std::numeric_limits<int64_t>::lowest());

		// wrapped for integers, also without builtins of the compiler
		uint8_t byte = 0;
		EXPECT_TRUE(add_overflow(200, 100, byte));
		EXPECT_EQ(byte, 44);
		EXPECT_TRUE(sub_overflow(1, 2, byte));
		EXPECT_EQ(byte, 255);
		EXPECT_TRUE(div_overflow(1000, 1, byte));
		EXPECT_EQ(byte, 232);
		int8_t small = 0;
		EXPECT_TRUE(utils::from_wide(utils::wide_int { 129, true }, small));
		EXPECT_EQ(small, 127);
		EXPECT_FALSE(utils::from_wide(utils::wide_int { 128, true }, small));
		EXPECT_EQ(small, -128);
	}
} // namespace mstd::test
