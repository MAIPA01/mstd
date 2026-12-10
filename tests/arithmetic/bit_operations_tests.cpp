#include <gtest/gtest.h>
#include <mstd/bit_operations.hpp>
#include <pch.hpp>

namespace mstd::test {
	TEST(ARITHMETIC_TESTS_BIT_OPERATIONS, ALL) {
		uint32_t i = 0x0000'000Fu;
		uint32_t j = mstd::swap_endians(i);

		i &= 0x0Fu;
		j &= 0x0F00'0000u;
		j >>= 24u;

		ASSERT_EQ(i, j);
	}

	TEST(ARITHMETIC_TESTS_BIT_OPERATIONS, ALL_SIZES) {
		static_assert(mstd::swap_endians(uint8_t { 0xAB }) == 0xAB);
		static_assert(mstd::swap_endians(uint16_t { 0x1234 }) == 0x3412);
		static_assert(mstd::swap_endians(0x1122'3344u) == 0x4433'2211u);
		static_assert(mstd::swap_endians(uint64_t { 0x0102'0304'0506'0708 }) == uint64_t { 0x0807'0605'0403'0201 });
		EXPECT_EQ(mstd::swap_endians(int16_t { 0x0180 }), int16_t { -32'767 });
		EXPECT_EQ(mstd::swap_endians(mstd::swap_endians(-123'456'789ll)), -123'456'789ll);
	}
} // namespace mstd::test