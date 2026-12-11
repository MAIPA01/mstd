#include <gtest/gtest.h>
#include <mstd/quat.hpp>
#include <pch.hpp>

namespace mstd::test {
// floats are compared with 4 ULPs tolerance
#define ASSERT_VEC3_FLOAT_EQ(a, b)               \
		do {                                     \
			const mstd::vec3 _a = (a), _b = (b); \
			ASSERT_FLOAT_EQ(_a.x(), _b.x());     \
			ASSERT_FLOAT_EQ(_a.y(), _b.y());     \
			ASSERT_FLOAT_EQ(_a.z(), _b.z());     \
	} while (0)

	TEST(ARITHMETIC_TESTS_QUAT, ALL) {
		// default constructor
		mstd::quat q;
		ASSERT_FLOAT_EQ(q.s, 0.f);
		ASSERT_VEC3_FLOAT_EQ(q.v, mstd::vec3());

		// scalar vector constructor
		q = mstd::quat(1.f, mstd::vec3(1.f));
		ASSERT_FLOAT_EQ(q.s, 1.f);
		ASSERT_VEC3_FLOAT_EQ(q.v, mstd::vec3(1.f));

		// scalar x y z constructor
		q = mstd::quat(2.f, 2.f, 2.f, 2.f);
		ASSERT_FLOAT_EQ(q.s, 2.f);
		ASSERT_VEC3_FLOAT_EQ(q.v, mstd::vec3(2.f, 2.f, 2.f));

		// copy constructor
		q = mstd::quat(mstd::quat());
		ASSERT_FLOAT_EQ(q.s, 0.f);
		ASSERT_VEC3_FLOAT_EQ(q.v, mstd::vec3());

		// rotation quat
		q = mstd::fquat::rotation(mstd::vec3(1.f, 0.f, 0.f), mstd::pi_v<float> / 2.f);
		ASSERT_FLOAT_EQ(q.s, 0.70710683f);
		ASSERT_VEC3_FLOAT_EQ(q.v, mstd::vec3(0.70710683f, 0.f, 0.f));

		// from euler angles
		q = mstd::fquat::from_euler_angles(mstd::vec3(90.f, 0.f, 0.f));
		ASSERT_FLOAT_EQ(q.s, 0.70710683f);
		ASSERT_VEC3_FLOAT_EQ(q.v, mstd::vec3(0.70710683f, 0.f, 0.f));

		// from radians
		q = mstd::fquat::from_radians(mstd::vec3(mstd::pi / 2.0, 0.f, 0.f));
		ASSERT_FLOAT_EQ(q.s, 0.70710683f);
		ASSERT_VEC3_FLOAT_EQ(q.v, mstd::vec3(0.70710683f, 0.f, 0.f));

		// get magintude
		ASSERT_FLOAT_EQ(q.magnitude(), 1.f);

		// normalized
		q = q.normalized();
		ASSERT_FLOAT_EQ(q.s, 0.70710683f);
		ASSERT_VEC3_FLOAT_EQ(q.v, mstd::vec3(0.70710683f, 0.f, 0.f));

		// conjugated
		q = q.conjugated();
		ASSERT_FLOAT_EQ(q.s, 0.70710683f);
		ASSERT_VEC3_FLOAT_EQ(q.v, mstd::vec3(-0.70710683f, -0.f, -0.f));

		// inverted
		q = q.inverted();
		ASSERT_FLOAT_EQ(q.s, 0.70710683f);
		ASSERT_VEC3_FLOAT_EQ(q.v, mstd::vec3(0.70710683f, 0.f, 0.f));

		// get radians
		mstd::vec3 v = q.to_radians();
		ASSERT_FLOAT_EQ(v.x(), mstd::pi_v<float> / 2.f);
		ASSERT_NEAR(v.y(), 0.f, 1e-6f);
		ASSERT_FLOAT_EQ(v.z(), 0.f);

		// get euler angles
		v = q.to_euler_angles();
		ASSERT_FLOAT_EQ(v.x(), 90.f);
		ASSERT_NEAR(v.y(), 0.f, 1e-4f);
		ASSERT_FLOAT_EQ(v.z(), 0.f);

		// get scalar
		ASSERT_FLOAT_EQ(q.scalar(q), 1.f);

		// quat + quat
		q = q + q;
		ASSERT_FLOAT_EQ(q.s, 1.41421366f);
		ASSERT_VEC3_FLOAT_EQ(q.v, mstd::vec3(1.41421366f, 0.f, 0.f));

		// quat - quat
		q = q - q;
		ASSERT_FLOAT_EQ(q.s, 0.f);
		ASSERT_VEC3_FLOAT_EQ(q.v, mstd::vec3(0.f, 0.f, 0.f));

		// quat * quat
		q = mstd::fquat::from_radians(mstd::vec3(mstd::pi / 2.0, 0.f, 0.f));
		q = q * q;
		// cos(pi/4)^2 - sin(pi/4)^2 is a rounding error (e.g. 7.6e-9 with Apple libm), not exactly 0
		ASSERT_NEAR(q.s, 0.f, 1e-6f);
		ASSERT_FLOAT_EQ(q.v.x(), 1.f);
		ASSERT_NEAR(q.v.y(), 0.f, 1e-6f);
		ASSERT_NEAR(q.v.z(), 0.f, 1e-6f);

		// quat * vec (vector is pure quaternion (0, v): (0, i) * (0, pi/2 * i) = (-pi/2, 0))
		q = q * mstd::vec3(mstd::pi_v<float> / 2.f, 0.f, 0.f);
		ASSERT_FLOAT_EQ(q.s, -mstd::pi_v<float> / 2.f);
		ASSERT_VEC3_FLOAT_EQ(q.v, mstd::vec3(0.f, 0.f, 0.f));

		// quat * scalar
		q = q * 2.f;
		ASSERT_FLOAT_EQ(q.s, -mstd::pi_v<float>);
		ASSERT_VEC3_FLOAT_EQ(q.v, mstd::vec3(0.f, 0.f, 0.f));

		// quat / quat
		q = q / q;
		ASSERT_FLOAT_EQ(q.s, 1.f);
		ASSERT_VEC3_FLOAT_EQ(q.v, mstd::vec3(0.f, 0.f, 0.f));

		// quat / scalar
		q = q / 2.f;
		ASSERT_FLOAT_EQ(q.s, 0.5f);
		ASSERT_VEC3_FLOAT_EQ(q.v, mstd::vec3(0.f, 0.f, 0.f));

		// -quat
		q = -q;
		ASSERT_FLOAT_EQ(q.s, -0.5f);
		ASSERT_VEC3_FLOAT_EQ(q.v, mstd::vec3(-0.f, -0.f, -0.f));

		// +quat
		q = +q;
		ASSERT_FLOAT_EQ(q.s, -0.5f);
		ASSERT_VEC3_FLOAT_EQ(q.v, mstd::vec3(-0.f, -0.f, -0.f));

		// --quat
		q = --q;
		ASSERT_FLOAT_EQ(q.s, -1.5f);
		ASSERT_VEC3_FLOAT_EQ(q.v, mstd::vec3(-1.f, -1.f, -1.f));

		// ++quat
		q = ++q;
		ASSERT_FLOAT_EQ(q.s, -0.5f);
		ASSERT_VEC3_FLOAT_EQ(q.v, mstd::vec3(0.f, 0.f, 0.f));

		// quat == quat
		ASSERT_TRUE(q == q);

		// quat != quat
		ASSERT_FALSE(q != q);
	}

	TEST(ARITHMETIC_TESTS_QUAT, ROTATION_PROPERTIES) {
		static_assert(sizeof(mstd::fquat) == 4 * sizeof(float));

		const mstd::fquat q		  = mstd::fquat::rotation(mstd::vec3(0.f, 0.f, 1.f), mstd::pi_v<float> / 2.f);
		const mstd::fquat rotated = q * mstd::vec3(1.f, 0.f, 0.f) * q.inverted();
		EXPECT_NEAR(rotated.v.x(), 0.f, 1e-6f);
		EXPECT_NEAR(rotated.v.y(), 1.f, 1e-6f);
		EXPECT_NEAR(rotated.s, 0.f, 1e-6f);

		const mstd::fquat identity = q * q.inverted();
		EXPECT_NEAR(identity.s, 1.f, 1e-6f);
		EXPECT_NEAR(identity.v.length(), 0.f, 1e-6f);
		EXPECT_NEAR(q.scalar(q), 1.f, 1e-6f);

		const mstd::vec3 angles(10.f, 20.f, 30.f);
		const mstd::vec3 back = mstd::fquat::from_euler_angles(angles).to_euler_angles();
			for (size_t i = 0; i != 3; ++i) { EXPECT_NEAR(back[i], angles[i], 1e-3f); }

		EXPECT_EQ(mstd::dquat(mstd::fquat(1.f, 2.f, 3.f, 4.f)), mstd::dquat(1.0, 2.0, 3.0, 4.0));
		EXPECT_EQ(mstd::fquat(2.f, 2.f, 2.f, 2.f) / 0.f, mstd::fquat(2.f, 2.f, 2.f, 2.f));
	}
} // namespace mstd::test