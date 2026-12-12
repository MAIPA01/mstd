#include <gtest/gtest.h>
#include <cmath>
#include <mstd/arithmetic.hpp>
#include <pch.hpp>

namespace mstd::test {
	TEST(ARITHMETIC_TESTS_MATH_FUNCTIONS, ALL) {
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

	TEST(ARITHMETIC_TESTS_MATH_FUNCTIONS, CONSTANTS_AND_COMPARISONS) {
		static_assert(mstd::pi_v<float> > 3.14159f && mstd::pi_v<float> < 3.1416f);
		static_assert(mstd::signum(-7) == -1 && mstd::step(2, 3) == 1);
		EXPECT_TRUE(mstd::is_equal(1, 1.00001f));
		EXPECT_FALSE(mstd::is_equal(1, 1.1));
		EXPECT_TRUE(mstd::is_not_equal(2u, 3u));
		EXPECT_FLOAT_NEAR(mstd::saturate(-0.5f), 0.f);
		EXPECT_FLOAT_NEAR(mstd::fract(-1.25f), 0.75f);
		EXPECT_NEAR(mstd::q_rsqrt(4.f), 0.5f, 1e-2f);
	}

	TEST(ARITHMETIC_TESTS_MATH_FUNCTIONS, DEVICE_HELPERS_ON_HOST) {
		const auto [sinA, cosA] = utils::sin_cos(0.5f);
		EXPECT_FLOAT_NEAR(sinA, std::sin(0.5f));
		EXPECT_FLOAT_NEAR(cosA, std::cos(0.5f));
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
} // namespace mstd::test
