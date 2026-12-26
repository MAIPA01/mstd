#include <gtest/gtest.h>
#include <cmath>
#include <cstdint>
#include <limits>
#include <mstd/arithmetic.hpp>
#include <pch.hpp>
#include <type_traits>

namespace mstd::test {
	TEST(math_functions, all) {
		// signum
		ASSERT_EQ(mstd::signum(0), 0);
		ASSERT_EQ(mstd::signum(1), 1);
		ASSERT_EQ(mstd::signum(-1), -1);

		ASSERT_EQ(mstd::signum(0u), 0);
		ASSERT_EQ(mstd::signum(1u), 1);

		ASSERT_FLOAT_NEAR(mstd::signum(0.f), 0.f);
		ASSERT_FLOAT_NEAR(mstd::signum(1.f), 1.f);
		ASSERT_FLOAT_NEAR(mstd::signum(-1.f), -1.f);

		// step
		ASSERT_EQ(mstd::step(1, 2), 1);
		ASSERT_EQ(mstd::step(1, 0), 0);

		// remap
		ASSERT_FLOAT_NEAR(mstd::remap(0.5f, 0.f, 1.f, -1.f, 1.f), 0.f);

		// deg_to_rad
		ASSERT_FLOAT_NEAR(mstd::deg_to_rad(90.0), mstd::pi / 2.0);

		// rad_to_deg
		ASSERT_FLOAT_NEAR(mstd::rad_to_deg(mstd::pi / 2.0), 90.0);

		// epsilon_eq
		ASSERT_TRUE(mstd::epsilon_equal(90.f, 90.1f, 0.1f));

		// saturate
		ASSERT_EQ(mstd::saturate(2), 1);

		// fract
		ASSERT_EQ(mstd::fract(1), 0);
		ASSERT_FLOAT_NEAR(mstd::fract(1.2f), 0.2f);

		// Q_rstqr
		ASSERT_FLOAT_NEAR(mstd::q_rsqrt(2.f), 0.70693f);
	}

	TEST(math_functions, constants_and_comparisons) {
		static_assert(mstd::pi_v<float> > 3.14159f && mstd::pi_v<float> < 3.1416f);
		static_assert(mstd::signum(-7) == -1 && mstd::step(2, 3) == 1);
		EXPECT_TRUE(mstd::is_equal(1, 1.00001f));
		EXPECT_FALSE(mstd::is_equal(1, 1.1));
		EXPECT_FALSE(mstd::is_equal(1, 2));
		EXPECT_FALSE(mstd::is_equal(-1, 1));
		EXPECT_TRUE(mstd::is_not_equal(2u, 3u));
		EXPECT_FLOAT_NEAR(mstd::saturate(-0.5f), 0.f);
		EXPECT_FLOAT_NEAR(mstd::fract(-1.25f), 0.75f);
		EXPECT_NEAR(mstd::q_rsqrt(4.f), 0.5f, 1e-2f);
	}

	TEST(math_functions, device_helpers_on_host) {
		const auto [sin_a, cos_a] = utils::sin_cos(0.5f);
		EXPECT_FLOAT_NEAR(sin_a, std::sin(0.5f));
		EXPECT_FLOAT_NEAR(cos_a, std::cos(0.5f));
		EXPECT_FLOAT_NEAR(utils::rsqrt(4.0), 0.5);

		enum class flag : unsigned char { off, on };
		const flag f   = flag::on;
		const bool b   = true;
		const double d = 1.5;
		const vec3 v   = { 1.f, 2.f, 3.f };
		const mat2 m   = { vec2(1.f, 2.f), vec2(3.f, 4.f) };
		const fquat q  = { 1.f, 2.f, 3.f, 4.f };
		EXPECT_EQ(ldg(&f), f);
		EXPECT_EQ(ldg(&b), b);
		EXPECT_EQ(ldg(&d), d);
		EXPECT_EQ(ldg(&v), v);
		EXPECT_EQ(ldg(&m), m);
		EXPECT_EQ(ldg(&q), q);
	}

	TEST(math_functions_regression, angles_from_integers) {
		static_assert(std::is_same_v<decltype(deg_to_rad(90)), double> && std::is_same_v<decltype(deg_to_rad(90.f)), float>);
		EXPECT_DOUBLE_EQ(deg_to_rad(90), pi / 2.);
		EXPECT_DOUBLE_EQ(rad_to_deg(3), 540. / pi);
		EXPECT_FLOAT_EQ(deg_to_rad(180.f), pi_v<float>);
	}

	TEST(math_functions_regression, remap_of_integers) {
		static_assert(remap(5, 0, 10, 0, 5) == 2 && remap(5, 0, 10, 0, 15) == 7 && remap(5, 0, 10, 0, 100) == 50);
		// reversed ranges, negative and unsigned values
		static_assert(remap(2, 0, 10, 10, 0) == 8 && remap(8, 10, 0, 0, 100) == 20 && remap(-5, -10, 0, -100, 100) == 0);
		static_assert(remap(2u, 0u, 10u, 10u, 0u) == 8u && remap(20, 0, 10, 0, 5) == 10 && remap(-10, 0, 10, 0, 5) == -5);
		// distances do not fit in the type
		constexpr int32_t low = std::numeric_limits<int32_t>::min(), high = std::numeric_limits<int32_t>::max();
		static_assert(remap(high, low, high, low, high) == high && remap(low, low, high, high, low) == high);
		static_assert(remap<uint8_t>(128, 0, 255, 0, 100) == 50);
		EXPECT_FLOAT_EQ(remap(5.f, 0.f, 10.f, 0.f, 5.f), 2.5f);
	}

	TEST(math_functions_regression, remap_of_an_empty_range) {
		static_assert(remap(5, 3, 3, 10, 20) == 10);
		SUCCEED();
	}

	TEST(math_functions_regression, equality_of_special_values) {
		constexpr float infinity = std::numeric_limits<float>::infinity();
		static_assert(is_equal(infinity, infinity) && !is_equal(infinity, -infinity) && !is_equal(infinity, 1.f));
		static_assert(epsilon_equal(1.f, 1.f, 0.f));
		// integers of different signs
		static_assert(!is_equal(-1, std::numeric_limits<uint32_t>::max()) && is_equal(5, 5u) &&
					  is_equal(int8_t { -1 }, int64_t { -1 }));
		static_assert(!is_equal(int64_t { -1 }, std::numeric_limits<uint64_t>::max()) && is_equal(true, 1));
		SUCCEED();
	}
} // namespace mstd::test
