#include <gtest/gtest.h>
#include <cmath>
#include <mstd/mat.hpp>
#include <mstd/quat.hpp>
#include <pch.hpp>

namespace mstd::test {
#define ASSERT_VEC3_FLOAT_NEAR(a, b)             \
		do {                                     \
			const mstd::vec3 _a = (a), _b = (b); \
			ASSERT_FLOAT_NEAR(_a.x(), _b.x());   \
			ASSERT_FLOAT_NEAR(_a.y(), _b.y());   \
			ASSERT_FLOAT_NEAR(_a.z(), _b.z());   \
	} while (0)

	TEST(quat, all) {
		// default constructor
		mstd::quat q;
		ASSERT_FLOAT_NEAR(q.s, 0.f);
		ASSERT_VEC3_FLOAT_NEAR(q.v, mstd::vec3());

		// scalar vector constructor
		q = mstd::quat(1.f, mstd::vec3(1.f));
		ASSERT_FLOAT_NEAR(q.s, 1.f);
		ASSERT_VEC3_FLOAT_NEAR(q.v, mstd::vec3(1.f));

		// scalar x y z constructor
		q = mstd::quat(2.f, 2.f, 2.f, 2.f);
		ASSERT_FLOAT_NEAR(q.s, 2.f);
		ASSERT_VEC3_FLOAT_NEAR(q.v, mstd::vec3(2.f, 2.f, 2.f));

		// copy constructor
		q = mstd::quat(mstd::quat());
		ASSERT_FLOAT_NEAR(q.s, 0.f);
		ASSERT_VEC3_FLOAT_NEAR(q.v, mstd::vec3());

		// rotation quat
		q = mstd::fquat::rotation(mstd::vec3(1.f, 0.f, 0.f), mstd::pi_v<float> / 2.f);
		ASSERT_FLOAT_NEAR(q.s, 0.70710683f);
		ASSERT_VEC3_FLOAT_NEAR(q.v, mstd::vec3(0.70710683f, 0.f, 0.f));

		// from euler angles
		q = mstd::fquat::from_euler_angles(mstd::vec3(90.f, 0.f, 0.f));
		ASSERT_FLOAT_NEAR(q.s, 0.70710683f);
		ASSERT_VEC3_FLOAT_NEAR(q.v, mstd::vec3(0.70710683f, 0.f, 0.f));

		// from radians
		q = mstd::fquat::from_radians(mstd::vec3(mstd::pi / 2.0, 0.f, 0.f));
		ASSERT_FLOAT_NEAR(q.s, 0.70710683f);
		ASSERT_VEC3_FLOAT_NEAR(q.v, mstd::vec3(0.70710683f, 0.f, 0.f));

		// get magintude
		ASSERT_FLOAT_NEAR(q.magnitude(), 1.f);

		// normalized
		q = q.normalized();
		ASSERT_FLOAT_NEAR(q.s, 0.70710683f);
		ASSERT_VEC3_FLOAT_NEAR(q.v, mstd::vec3(0.70710683f, 0.f, 0.f));

		// conjugated
		q = q.conjugated();
		ASSERT_FLOAT_NEAR(q.s, 0.70710683f);
		ASSERT_VEC3_FLOAT_NEAR(q.v, mstd::vec3(-0.70710683f, -0.f, -0.f));

		// inverted
		q = q.inverted();
		ASSERT_FLOAT_NEAR(q.s, 0.70710683f);
		ASSERT_VEC3_FLOAT_NEAR(q.v, mstd::vec3(0.70710683f, 0.f, 0.f));

		// get radians
		mstd::vec3 v = q.to_radians();
		ASSERT_FLOAT_NEAR(v.x(), mstd::pi_v<float> / 2.f);
		ASSERT_NEAR(v.y(), 0.f, 1e-6f);
		ASSERT_FLOAT_NEAR(v.z(), 0.f);

		// get euler angles
		v = q.to_euler_angles();
		ASSERT_FLOAT_NEAR(v.x(), 90.f);
		ASSERT_NEAR(v.y(), 0.f, 1e-4f);
		ASSERT_FLOAT_NEAR(v.z(), 0.f);

		// get scalar
		ASSERT_FLOAT_NEAR(q.scalar(q), 1.f);

		// quat + quat
		q = q + q;
		ASSERT_FLOAT_NEAR(q.s, 1.41421366f);
		ASSERT_VEC3_FLOAT_NEAR(q.v, mstd::vec3(1.41421366f, 0.f, 0.f));

		// quat - quat
		q = q - q;
		ASSERT_FLOAT_NEAR(q.s, 0.f);
		ASSERT_VEC3_FLOAT_NEAR(q.v, mstd::vec3(0.f, 0.f, 0.f));

		// quat * quat
		q = mstd::fquat::from_radians(mstd::vec3(mstd::pi / 2.0, 0.f, 0.f));
		q = q * q;
		ASSERT_FLOAT_NEAR(q.s, 0.f);
		ASSERT_FLOAT_NEAR(q.v.x(), 1.f);
		ASSERT_FLOAT_NEAR(q.v.y(), 0.f);
		ASSERT_FLOAT_NEAR(q.v.z(), 0.f);

		// quat * vec (vector is pure quaternion (0, v): (0, i) * (0, pi/2 * i) = (-pi/2, 0))
		q = q * mstd::vec3(mstd::pi_v<float> / 2.f, 0.f, 0.f);
		ASSERT_FLOAT_NEAR(q.s, -mstd::pi_v<float> / 2.f);
		ASSERT_VEC3_FLOAT_NEAR(q.v, mstd::vec3(0.f, 0.f, 0.f));

		// quat * scalar
		q = q * 2.f;
		ASSERT_FLOAT_NEAR(q.s, -mstd::pi_v<float>);
		ASSERT_VEC3_FLOAT_NEAR(q.v, mstd::vec3(0.f, 0.f, 0.f));

		// quat / quat
		q = q / q;
		ASSERT_FLOAT_NEAR(q.s, 1.f);
		ASSERT_VEC3_FLOAT_NEAR(q.v, mstd::vec3(0.f, 0.f, 0.f));

		// quat / scalar
		q = q / 2.f;
		ASSERT_FLOAT_NEAR(q.s, 0.5f);
		ASSERT_VEC3_FLOAT_NEAR(q.v, mstd::vec3(0.f, 0.f, 0.f));

		// -quat
		q = -q;
		ASSERT_FLOAT_NEAR(q.s, -0.5f);
		ASSERT_VEC3_FLOAT_NEAR(q.v, mstd::vec3(-0.f, -0.f, -0.f));

		// +quat
		q = +q;
		ASSERT_FLOAT_NEAR(q.s, -0.5f);
		ASSERT_VEC3_FLOAT_NEAR(q.v, mstd::vec3(-0.f, -0.f, -0.f));

		// --quat
		q = --q;
		ASSERT_FLOAT_NEAR(q.s, -1.5f);
		ASSERT_VEC3_FLOAT_NEAR(q.v, mstd::vec3(-1.f, -1.f, -1.f));

		// ++quat
		q = ++q;
		ASSERT_FLOAT_NEAR(q.s, -0.5f);
		ASSERT_VEC3_FLOAT_NEAR(q.v, mstd::vec3(0.f, 0.f, 0.f));

		// quat == quat
		ASSERT_TRUE(q == q);

		// quat != quat
		ASSERT_FALSE(q != q);
	}

	TEST(quat, rotation_properties) {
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

	TEST(quat, structured_bindings) {
		mstd::fquat q(1.f, 2.f, 3.f, 4.f);
		auto& [s, v] = q; // scalar and vector part
		EXPECT_EQ(s, 1.f);
		EXPECT_EQ(v, mstd::vec3(2.f, 3.f, 4.f));
		v.z() = 5.f;
		EXPECT_EQ(q.v.z(), 5.f);
	}

	TEST(quat, zero_quaternion_and_comparison) {
		const fquat zero(0.f, 0.f, 0.f, 0.f);
		ASSERT_VEC3_FLOAT_NEAR(zero.to_radians(), vec3(0.f, 0.f, 0.f));

		const fquat q(1.f, 2.f, 3.f, 4.f);
		EXPECT_TRUE(q == fquat(1.f, 2.f, 3.f, 4.f));
		EXPECT_FALSE(q == fquat(2.f, 2.f, 3.f, 4.f)); // other scalar part
		EXPECT_FALSE(q == fquat(1.f, 2.f, 3.f, 5.f)); // other vector part
	}

// GCC evaluates <cmath> in constant expressions, other compilers from __cpp_lib_constexpr_cmath
#if _MSTD_HAS_CXX20 && ((defined(__GNUC__) && !defined(__clang__)) || defined(__cpp_lib_constexpr_cmath))
	TEST(quat, constexpr_math) {
		constexpr float right_angle = pi_v<float> / 2.f;
		static_assert(vec3(3.f, 4.f, 0.f).length() == 5.f);
		static_assert(vec3(0.f, 2.f, 0.f).normalized().y() == 1.f);
		constexpr mat4 rotation = mat4::rot_z(right_angle);
		static_assert(rotation[0][1] == 1.f && rotation[1][0] == -1.f);
		constexpr fquat q = fquat::rotation(vec3(0.f, 0.f, 1.f), right_angle);
		static_assert(q.s > 0.707f && q.s < 0.708f && q.v.z() > 0.707f && q.v.z() < 0.708f);
		constexpr vec3 angles = q.to_radians();
		static_assert(angles.z() > 1.57f && angles.z() < 1.571f);
		constexpr mat4 projection = mat4::perspective(1.f, 2.f, 1.f, 3.f);
		static_assert(projection[2][3] == -1.f);
		SUCCEED();
	}
#endif

	TEST(quat_regression, scalar_of_the_same_quaternion) {
		fquat q(2.f, 4.f, 6.f, 8.f);
		q /= q.s;
		EXPECT_EQ(q, fquat(1.f, 2.f, 3.f, 4.f));
		q *= q.v[0];
		EXPECT_EQ(q, fquat(2.f, 4.f, 6.f, 8.f));
	}

	// the pitch was NaN, when rounding gave a sine greater than 1
	template<class T>
	void check_angles_near_gimbal_lock(const T tolerance) {
			for (const T pitch : { T(-90), T(90), T(89.99), T(-89.99), T(89), T(-45), T(0) }) {
					for (int roll = -180; roll <= 180; roll += 15) {
							for (int yaw = -180; yaw <= 180; yaw += 15) {
								const quat<T> q	  = quat<T>::from_euler_angles(vec<3, T>(roll, pitch, yaw));
								const auto angles = q.to_euler_angles();
								EXPECT_NEAR(angles[1], pitch, T(0.05));
								// other angles can give the same rotation: q and -q are equal rotations
								const quat<T> same = quat<T>::from_euler_angles(angles);
								EXPECT_NEAR(std::abs(same.scalar(q)), T(1), tolerance) << roll << ' ' << pitch << ' ' << yaw;
							}
					}
			}
	}

	TEST(quat_regression, euler_angles_of_gimbal_lock) {
		check_angles_near_gimbal_lock(1e-5f);
		check_angles_near_gimbal_lock(1e-12);
		const vec3 angles = fquat::from_euler_angles(vec3(0.f, 90.f, 0.f)).to_euler_angles();
		EXPECT_NEAR(angles[0], 0.f, 0.01f);
		EXPECT_NEAR(angles[1], 90.f, 0.01f);
		EXPECT_EQ(angles[2], 0.f);
	}

	TEST(quat_regression, normalize_zero) { EXPECT_EQ(fquat().normalized(), fquat()); }
} // namespace mstd::test
