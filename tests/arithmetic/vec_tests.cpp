#include <gtest/gtest.h>
#include <cmath>
#include <cstdint>
#include <iomanip>
#include <limits>
#include <mstd/mat.hpp>
#include <mstd/vec.hpp>
#include <pch.hpp>
#include <sstream>
#include <type_traits>
#include <utility>

namespace mstd::test {
	// zero not known to the optimizer: MSVC warns in Release (C4723) about a division by a constant equal to zero
	template<class T>
	T runtime_zero() {
		const volatile T zero = T(0);
		return zero;
	}

	TEST(vec, all) {
		// default constructor
		mstd::vec3 v3;
		ASSERT_FLOAT_NEAR(v3.x(), 0.f);
		ASSERT_FLOAT_NEAR(v3.y(), 0.f);
		ASSERT_FLOAT_NEAR(v3.z(), 0.f);

		// values constructor
		v3 = mstd::vec3(1.f, 1.f, 1.f);
		ASSERT_FLOAT_NEAR(v3.x(), 1.f);
		ASSERT_FLOAT_NEAR(v3.y(), 1.f);
		ASSERT_FLOAT_NEAR(v3.z(), 1.f);

		// other vec with values constructor
		v3 = mstd::vec3(mstd::vec2(2.f, 2.f), 2.f);
		ASSERT_FLOAT_NEAR(v3.x(), 2.f);
		ASSERT_FLOAT_NEAR(v3.y(), 2.f);
		ASSERT_FLOAT_NEAR(v3.z(), 2.f);

		// table constructor
		v3 = mstd::vec3({ 3.f, 3.f, 3.f });
		ASSERT_FLOAT_NEAR(v3.x(), 3.f);
		ASSERT_FLOAT_NEAR(v3.y(), 3.f);
		ASSERT_FLOAT_NEAR(v3.z(), 3.f);

		// pointer constructor
		float* values = new float[3] { 4.f, 4.f, 4.f };
		v3			  = mstd::vec3(values, 3);
		ASSERT_FLOAT_NEAR(v3.x(), 4.f);
		ASSERT_FLOAT_NEAR(v3.y(), 4.f);
		ASSERT_FLOAT_NEAR(v3.z(), 4.f);
		delete[] values;

		// cross vec constructor
		v3 = mstd::vec3(mstd::vec3(1.f, 0.f, 0.f), mstd::vec3(0.f, 0.f, 1.f));
		ASSERT_FLOAT_NEAR(v3.x(), 0.f);
		ASSERT_FLOAT_NEAR(v3.y(), -1.f);
		ASSERT_FLOAT_NEAR(v3.z(), 0.f);

		// zero
		v3 = mstd::vec3::zero();
		ASSERT_FLOAT_NEAR(v3.x(), 0.f);
		ASSERT_FLOAT_NEAR(v3.y(), 0.f);
		ASSERT_FLOAT_NEAR(v3.z(), 0.f);

		// one
		v3 = mstd::vec3::one();
		ASSERT_FLOAT_NEAR(v3.x(), 1.f);
		ASSERT_FLOAT_NEAR(v3.y(), 1.f);
		ASSERT_FLOAT_NEAR(v3.z(), 1.f);

		// fill
		v3 = mstd::vec3::fill(2.f);
		ASSERT_FLOAT_NEAR(v3.x(), 2.f);
		ASSERT_FLOAT_NEAR(v3.y(), 2.f);
		ASSERT_FLOAT_NEAR(v3.z(), 2.f);

		// is_zero
		ASSERT_FALSE(v3.is_zero());

		// is_one
		ASSERT_FALSE(v3.is_one());

		// is_filled
		ASSERT_TRUE(v3.is_filled_with(2.f));

		// is_normalized
		ASSERT_FALSE(v3.is_normalized());

		// x, r
		mstd::vec4 v4 = mstd::vec4(1.f, 2.f, 3.f, 4.f);
		ASSERT_FLOAT_NEAR(v4.x(), 1.f);
		ASSERT_FLOAT_NEAR(v4.r(), 1.f);

		// y, g
		ASSERT_FLOAT_NEAR(v4.y(), 2.f);
		ASSERT_FLOAT_NEAR(v4.g(), 2.f);

		// z, b
		ASSERT_FLOAT_NEAR(v4.z(), 3.f);
		ASSERT_FLOAT_NEAR(v4.b(), 3.f);

		// w, a
		ASSERT_FLOAT_NEAR(v4.w(), 4.f);
		ASSERT_FLOAT_NEAR(v4.a(), 4.f);

		// length
		ASSERT_FLOAT_NEAR(v3.length(), 3.4641016f);

		// normalized
		v3 = v3.normalized();
		ASSERT_FLOAT_NEAR(v3.x(), 0.57735026f);
		ASSERT_FLOAT_NEAR(v3.y(), 0.57735026f);
		ASSERT_FLOAT_NEAR(v3.z(), 0.57735026f);

		// dot
		ASSERT_FLOAT_NEAR(v3.dot(v3), 0.99999994f);

		// angle_between
		ASSERT_FLOAT_NEAR(v3.angle_between(mstd::vec3(1.f, 0.f, 0.f)), 0.95531654f);

		// reflected
		v3 = v3.reflected(mstd::vec3(0.f, 1.f, 0.f));
		ASSERT_FLOAT_NEAR(v3.x(), 0.57735026f);
		ASSERT_FLOAT_NEAR(v3.y(), -0.57735026f);
		ASSERT_FLOAT_NEAR(v3.z(), 0.57735026f);

		// refracted
		v3 = v3.refracted(mstd::vec3(0.f, 1.f, 0.f), 0.5f);
		ASSERT_FLOAT_NEAR(v3.x(), 0.28867513f);
		ASSERT_FLOAT_NEAR(v3.y(), -0.91287093f);
		ASSERT_FLOAT_NEAR(v3.z(), 0.28867513f);

		// saturated
		v3 = mstd::vec3(11.5f, -16.f, 11.5f);
		v3 = v3.saturated();
		ASSERT_FLOAT_NEAR(v3.x(), 1.f);
		ASSERT_FLOAT_NEAR(v3.y(), 0.f);
		ASSERT_FLOAT_NEAR(v3.z(), 1.f);

		// fracted
		v3 = v3.fracted();
		ASSERT_FLOAT_NEAR(v3.x(), 0.f);
		ASSERT_FLOAT_NEAR(v3.y(), 0.f);
		ASSERT_FLOAT_NEAR(v3.z(), 0.f);

		// modded scalar
		v3 = mstd::vec3(1.f, 2.f, 3.f);
		v3 = v3.modded(2.f);
		ASSERT_FLOAT_NEAR(v3.x(), 1.f);
		ASSERT_FLOAT_NEAR(v3.y(), 0.f);
		ASSERT_FLOAT_NEAR(v3.z(), 1.f);

		// modded vec
		v3 = v3.modded(mstd::vec3(1.f, 2.f, 3.f));
		ASSERT_FLOAT_NEAR(v3.x(), 0.f);
		ASSERT_FLOAT_NEAR(v3.y(), 0.f);
		ASSERT_FLOAT_NEAR(v3.z(), 1.f);

		// powwed scalar
		v3 = mstd::vec3(1.f, 2.f, 3.f);
		v3 = v3.powed(2.f);
		ASSERT_FLOAT_NEAR(v3.x(), 1.f);
		ASSERT_FLOAT_NEAR(v3.y(), 4.f);
		ASSERT_FLOAT_NEAR(v3.z(), 9.f);

		// powwed vec
		v3 = v3.powed(mstd::vec3(1.f, 2.f, 1.f));
		ASSERT_FLOAT_NEAR(v3.x(), 1.f);
		ASSERT_FLOAT_NEAR(v3.y(), 16.f);
		ASSERT_FLOAT_NEAR(v3.z(), 9.f);

		// clamped value
		v3 = v3.clamped(2.f, 10.f);
		ASSERT_FLOAT_NEAR(v3.x(), 2.f);
		ASSERT_FLOAT_NEAR(v3.y(), 10.f);
		ASSERT_FLOAT_NEAR(v3.z(), 9.f);

		// clamped vec
		v3 = v3.clamped(mstd::vec3(3.f, 1.f, 10.f), mstd::vec3(4.f, 11.f, 12.f));
		ASSERT_FLOAT_NEAR(v3.x(), 3.f);
		ASSERT_FLOAT_NEAR(v3.y(), 10.f);
		ASSERT_FLOAT_NEAR(v3.z(), 10.f);

		// stepped value
		v3 = v3.stepped(4.f);
		ASSERT_FLOAT_NEAR(v3.x(), 0.f);
		ASSERT_FLOAT_NEAR(v3.y(), 1.f);
		ASSERT_FLOAT_NEAR(v3.z(), 1.f);

		// stepped vec
		v3 = mstd::vec3(1.f, 2.f, 3.f);
		v3 = v3.stepped(mstd::vec3(0.f, 3.f, 4.f));
		ASSERT_FLOAT_NEAR(v3.x(), 1.f);
		ASSERT_FLOAT_NEAR(v3.y(), 0.f);
		ASSERT_FLOAT_NEAR(v3.z(), 0.f);

		// rotated
		v3 = v3.rotated(mstd::vec3(1.f, 0.f, 0.f), mstd::pi_v<float> / 2.f);
		ASSERT_FLOAT_NEAR(v3.x(), 1.0000001f);
		ASSERT_FLOAT_NEAR(v3.y(), 0.f);
		ASSERT_FLOAT_NEAR(v3.z(), 0.f);

		// vec + vec
		v3 = v3 + v3;
		ASSERT_FLOAT_NEAR(v3.x(), 2.0000002f);
		ASSERT_FLOAT_NEAR(v3.y(), 0.f);
		ASSERT_FLOAT_NEAR(v3.z(), 0.f);

		// vec + scalar
		v3 = v3 + 2.f;
		ASSERT_FLOAT_NEAR(v3.x(), 4.0000002f);
		ASSERT_FLOAT_NEAR(v3.y(), 2.f);
		ASSERT_FLOAT_NEAR(v3.z(), 2.f);

		// vec - vec
		v3 = v3 - v3;
		ASSERT_FLOAT_NEAR(v3.x(), 0.f);
		ASSERT_FLOAT_NEAR(v3.y(), 0.f);
		ASSERT_FLOAT_NEAR(v3.z(), 0.f);

		// vec - scalar
		v3 = v3 - 2.f;
		ASSERT_FLOAT_NEAR(v3.x(), -2.f);
		ASSERT_FLOAT_NEAR(v3.y(), -2.f);
		ASSERT_FLOAT_NEAR(v3.z(), -2.f);

		// vec * vec
		v3 = v3 * v3;
		ASSERT_FLOAT_NEAR(v3.x(), 4.f);
		ASSERT_FLOAT_NEAR(v3.y(), 4.f);
		ASSERT_FLOAT_NEAR(v3.z(), 4.f);

		// vec * scalar
		v3 = v3 * 2.f;
		ASSERT_FLOAT_NEAR(v3.x(), 8.f);
		ASSERT_FLOAT_NEAR(v3.y(), 8.f);
		ASSERT_FLOAT_NEAR(v3.z(), 8.f);

		// vec / vec
		v3 = v3 / v3;
		ASSERT_FLOAT_NEAR(v3.x(), 1.f);
		ASSERT_FLOAT_NEAR(v3.y(), 1.f);
		ASSERT_FLOAT_NEAR(v3.z(), 1.f);

		// vec / scalar
		v3 = v3 / 2.f;
		ASSERT_FLOAT_NEAR(v3.x(), 0.5f);
		ASSERT_FLOAT_NEAR(v3.y(), 0.5f);
		ASSERT_FLOAT_NEAR(v3.z(), 0.5f);

		// +vec
		v3 = +v3;
		ASSERT_FLOAT_NEAR(v3.x(), 0.5f);
		ASSERT_FLOAT_NEAR(v3.y(), 0.5f);
		ASSERT_FLOAT_NEAR(v3.z(), 0.5f);

		// -vec
		v3 = -v3;
		ASSERT_FLOAT_NEAR(v3.x(), -0.5f);
		ASSERT_FLOAT_NEAR(v3.y(), -0.5f);
		ASSERT_FLOAT_NEAR(v3.z(), -0.5f);

		// ++vec
		v3 = ++v3;
		ASSERT_FLOAT_NEAR(v3.x(), 0.5f);
		ASSERT_FLOAT_NEAR(v3.y(), 0.5f);
		ASSERT_FLOAT_NEAR(v3.z(), 0.5f);

		// --vec
		v3 = --v3;
		ASSERT_FLOAT_NEAR(v3.x(), -0.5f);
		ASSERT_FLOAT_NEAR(v3.y(), -0.5f);
		ASSERT_FLOAT_NEAR(v3.z(), -0.5f);

		// vec == vec
		ASSERT_TRUE(v3 == v3);

		// vec != vec
		ASSERT_FALSE(v3 != v3);

		// resinterpret_cast<T*>(vec)
		values = reinterpret_cast<float*>(&v3);
		ASSERT_FLOAT_NEAR(values[0], -0.5f);
		ASSERT_FLOAT_NEAR(values[1], -0.5f);
		ASSERT_FLOAT_NEAR(values[2], -0.5f);

		// []
		ASSERT_FLOAT_NEAR(v3[0u], -0.5f);
		ASSERT_FLOAT_NEAR(v3[1u], -0.5f);
		ASSERT_FLOAT_NEAR(v3[2u], -0.5f);
	}

	TEST(vec, memory_layout) {
		static_assert(sizeof(mstd::vec2) == 2 * sizeof(float));
		static_assert(sizeof(mstd::dvec3) == 3 * sizeof(double));
		static_assert(sizeof(mstd::ucvec4) == 4);
		static_assert(std::is_trivially_copyable_v<mstd::vec4>);
		static_assert(std::is_standard_layout_v<mstd::vec4>);

		// alignment never changes sizes, only types with size multiple of 16 bytes get 16 byte alignment
		static_assert(sizeof(mstd::vec3) == 12 && sizeof(mstd::vec4) == 16 && sizeof(mstd::fquat) == 16);
		static_assert(sizeof(mstd::mat4) == 64 && sizeof(mstd::dquat) == 32 && sizeof(mstd::mat3) == 36);
#ifdef MSTD_ENABLE_ALIGNED_TYPES
		static_assert(alignof(mstd::vec4) == 16 && alignof(mstd::dvec2) == 16 && alignof(mstd::mat4) == 16);
		static_assert(alignof(mstd::fquat) == 16 && alignof(mstd::dquat) == 16);
#else
		static_assert(alignof(mstd::vec4) == alignof(float) && alignof(mstd::mat4) == alignof(float));
		static_assert(alignof(mstd::fquat) == alignof(float) && alignof(mstd::dvec2) == alignof(double));
#endif
		static_assert(alignof(mstd::vec3) == alignof(float) && alignof(mstd::ucvec4) == 1);

		const mstd::vec3 v(1.f, 2.f, 3.f);
		EXPECT_EQ(v.data(), static_cast<const float*>(v));
		EXPECT_FLOAT_NEAR(v.data()[2], 3.f);
	}

	TEST(vec, constexpr) {
		constexpr mstd::ivec3 a(1, 2, 3);
		constexpr mstd::ivec3 zero;
		static_assert(a[2] == 3 && zero[0] == 0);
#if _MSTD_HAS_CXX20
		static_assert((a + a)[1] == 4);
		static_assert(a.dot(mstd::ivec3(1, 1, 1)) == 6);
		static_assert(a.cross(mstd::ivec3(0, 0, 1)) == mstd::ivec3(2, -1, 0));
		static_assert(mstd::ivec4(a, 4).w() == 4);
#endif
		SUCCEED();
	}

	TEST(vec, conversions) {
		const mstd::vec4 big(1.5f, 2.5f, 3.5f, 4.5f);
		const mstd::ivec2 small(big);
		EXPECT_EQ(small, mstd::ivec2(1, 2));

		const mstd::dvec4 widened(small);
		EXPECT_EQ(widened, mstd::dvec4(1.0, 2.0, 0.0, 0.0));

		const int values[] = { 7, 8, 9, 10, 11 };
		EXPECT_EQ(mstd::ivec3(values), mstd::ivec3(7, 8, 9));
		EXPECT_EQ(mstd::ivec3(values, 2), mstd::ivec3(7, 8, 0));

		EXPECT_FALSE(mstd::ivec2(1, 2) == mstd::ivec3(1, 2, 0));
		EXPECT_TRUE(mstd::ivec2(1, 2) != mstd::ivec3(1, 2, 0));
	}

	TEST(vec, integer_operations) {
		mstd::ivec3 v(7, -7, 9);
		EXPECT_EQ(v.modded(4), mstd::ivec3(3, -3, 1));
		EXPECT_EQ(v / 2, mstd::ivec3(3, -3, 4));
		EXPECT_EQ(v / 0, v);								// division by zero leaves vector unchanged
		EXPECT_EQ(v / mstd::ivec3(runtime_zero<int>()), v); // division by zero vector too
		EXPECT_EQ(v.clamped(0, 8), mstd::ivec3(7, 0, 8));
		EXPECT_EQ(2 * v, mstd::ivec3(14, -14, 18));
		EXPECT_EQ(v++, mstd::ivec3(7, -7, 9));
		EXPECT_EQ(v--, mstd::ivec3(8, -6, 10));
		EXPECT_EQ(v, mstd::ivec3(7, -7, 9));
	}

	TEST(vec, free_functions) {
		const mstd::vec3 a(1.f, 0.f, 0.f);
		const mstd::vec3 b(0.f, 2.f, 0.f);
		EXPECT_FLOAT_NEAR(mstd::length(b), 2.f);
		EXPECT_EQ(mstd::normalize(b), mstd::vec3(0.f, 1.f, 0.f));
		EXPECT_EQ(mstd::normalize(mstd::vec3()), mstd::vec3()); // zero vector stays zero
		EXPECT_FLOAT_NEAR(mstd::dot(a, b), 0.f);
		EXPECT_EQ(mstd::cross(a, b), mstd::vec3(0.f, 0.f, 2.f));
		EXPECT_FLOAT_NEAR(mstd::angle_between(a, b), mstd::pi_v<float> / 2.f);
		EXPECT_FLOAT_NEAR(mstd::angle_between(a, a), 0.f); // acos argument is clamped
		EXPECT_EQ(mstd::max(a, b), mstd::vec3(1.f, 2.f, 0.f));
		EXPECT_EQ(mstd::min(a, b), mstd::vec3(0.f, 0.f, 0.f));
		EXPECT_EQ(mstd::reflect(mstd::vec3(1.f, -1.f, 0.f), mstd::vec3(0.f, 1.f, 0.f)), mstd::vec3(1.f, 1.f, 0.f));
		EXPECT_EQ(mstd::saturate(mstd::vec2(-1.f, 2.f)), mstd::vec2(0.f, 1.f));
		EXPECT_EQ(mstd::step(0.5f, mstd::vec2(0.f, 1.f)), mstd::vec2(0.f, 1.f));
		EXPECT_EQ(mstd::pow(mstd::vec2(2.f, 3.f), 2.f), mstd::vec2(4.f, 9.f));
		EXPECT_EQ(mstd::clamp(mstd::vec2(-1.f, 2.f), 0.f, 1.f), mstd::vec2(0.f, 1.f));
		EXPECT_EQ(mstd::mod(mstd::vec2(5.f, -1.f), 3.f), mstd::vec2(2.f, 2.f));
		EXPECT_EQ(mstd::fract(mstd::vec2(1.25f, -0.25f)), mstd::vec2(0.25f, 0.75f));
		EXPECT_TRUE(mstd::vec3(0.f, 0.f, 1.f).is_normalized());
	}

	TEST(vec, rotation_matches_matrix) {
		const mstd::vec3 axis(1.f, 2.f, 3.f);
		const mstd::vec3 point(4.f, -5.f, 6.f);
		const mstd::vec3 rotated  = point.rotated(axis, 0.7f);
		const mstd::vec4 expected = mstd::mat4::rot(axis, 0.7f) * mstd::vec4(point, 1.f);
			for (size_t i = 0; i != 3; ++i) { EXPECT_NEAR(rotated[i], expected[i], 1e-4f); }
		EXPECT_NEAR(rotated.length(), point.length(), 1e-4f);
	}

	TEST(vec, stream) {
		std::ostringstream oss;
		oss << mstd::ivec3(1, 2, 3);
		EXPECT_EQ(oss.str(), "[1, 2, 3]");
	}

	TEST(vec, size_names) {
		ivec3 size(1, 2, 3);
		EXPECT_EQ(size.width(), size.x());
		EXPECT_EQ(size.height(), size.y());
		EXPECT_EQ(size.depth(), size.z());

		size.width()  = 4;
		size.height() = 5;
		size.depth()  = 6;
		EXPECT_EQ(size, ivec3(4, 5, 6));

		const ivec2 const_size(7, 8);
		EXPECT_EQ(const_size.width(), 7);
		EXPECT_EQ(const_size.height(), 8);
	}

	TEST(vec, texture_coordinate_names) {
		ivec4 coords(1, 2, 3, 4);
		EXPECT_EQ(coords.s(), 1);
		EXPECT_EQ(coords.t(), 2);
		EXPECT_EQ(coords.p(), 3);
		EXPECT_EQ(coords.q(), 4);

		coords.t() = 7;
		EXPECT_EQ(coords.y(), 7);
		EXPECT_EQ((coords.swizzle<'t', 's'>()), ivec2(7, 1));
		EXPECT_EQ((coords.set_swizzle<'q', 'p'>(ivec2(9, 8))), ivec4(1, 7, 8, 9));

		ivec2 uv(5, 6);
		EXPECT_EQ(uv.u(), 5);
		EXPECT_EQ(uv.v(), 6);
		uv.u() = 3;
		EXPECT_EQ((uv.swizzle<'v', 'u'>()), ivec2(6, 3));
	}

	TEST(vec, structured_bindings) {
		static_assert(std::tuple_size_v<ivec3> == 3);
		static_assert(std::is_same_v<std::tuple_element_t<1, vec2>, float>);

		ivec3 v(1, 2, 3);
		auto [x, y, z] = v; // copies
		EXPECT_EQ(x + y + z, 6);

		auto& [rx, ry, rz] = v; // references to the components
		rx				   = 4;
		rz				   = 6;
		EXPECT_EQ(v, ivec3(4, 2, 6));

		const auto& [cx, cy] = ivec2(5, 6);
		EXPECT_EQ(cx * cy, 30);

		EXPECT_EQ(v.get<1>(), 2);
		static_assert(std::is_same_v<decltype(std::move(v).get<0>()), int&&>);
	}

	TEST(vec, swizzle) {
		constexpr ivec4 v(1, 2, 3, 4);
		static_assert(v.swizzle<'w', 'x'>()[0] == 4 && v.swizzle<'w', 'x'>()[1] == 1); // constexpr
		EXPECT_EQ((v.swizzle<'z', 'y', 'x'>()), ivec3(3, 2, 1));
		EXPECT_EQ((v.swizzle<'x', 'x', 'y', 'y'>()), ivec4(1, 1, 2, 2));
		EXPECT_EQ((v.swizzle<'b', 'g', 'r', 'a'>()), ivec4(3, 2, 1, 4));
		EXPECT_EQ((v.swizzle<3, 0>()), ivec2(4, 1));
		EXPECT_EQ(v.swizzle<'a'>(), ivec1(4));
		EXPECT_EQ((vec2(1.f, 2.f).swizzle<'y', 'x', 'y'>()), vec3(2.f, 1.f, 2.f));

		ivec4 w = v;
		w.set_swizzle<'x', 'w'>(ivec2(9, 8));
		EXPECT_EQ(w, ivec4(9, 2, 3, 8));
		EXPECT_EQ(w.set_swizzle<2>(ivec1(7)), ivec4(9, 2, 7, 8));
		EXPECT_EQ((w.set_swizzle<'b', 'r', 'g'>(ivec3(5, 6, 7))), ivec4(6, 7, 5, 8));
	}

	TEST(vec, zero_vectors) {
		const vec3 zero;
		const vec3 x(1.f, 0.f, 0.f);
		EXPECT_FLOAT_NEAR(x.angle_between(zero), 0.f);
		EXPECT_FLOAT_NEAR(zero.angle_between(x), 0.f);
		EXPECT_FLOAT_NEAR(x.angle_between(vec3(0.f, 2.f, 0.f)), pi_v<float> / 2.f);

		vec3 divided(2.f, 4.f, 6.f);
		divided /= vec3(runtime_zero<float>()); // leaves the vector unchanged
		EXPECT_EQ(divided, vec3(2.f, 4.f, 6.f));
		divided /= vec3(2.f, 4.f, 6.f);
		EXPECT_EQ(divided, vec3(1.f, 1.f, 1.f));
	}

	// scalars can be references to components of the changed vector
	TEST(vec_regression, scalar_of_the_same_vector) {
		vec3 v(2.f, 4.f, 8.f);
		v /= v[0];
		EXPECT_EQ(v, vec3(1.f, 2.f, 4.f));
		v *= v.z();
		EXPECT_EQ(v, vec3(4.f, 8.f, 16.f));
		v -= v[0];
		EXPECT_EQ(v, vec3(0.f, 4.f, 12.f));
		v += v[1];
		EXPECT_EQ(v, vec3(4.f, 8.f, 16.f));
		v.clamp(v[1], v[1]);
		EXPECT_EQ(v, vec3(8.f, 8.f, 8.f));

		ivec3 i(3, 7, 8);
		i.mod(i[0]);
		EXPECT_EQ(i, ivec3(0, 1, 2));
		vec2 p(2.f, 3.f);
		p.pow(p[0]);
		EXPECT_EQ(p, vec2(4.f, 9.f));
		vec2 s(0.5f, 0.25f);
		s.step(s[0]);
		EXPECT_EQ(s, vec2(1.f, 0.f));
	}

	TEST(vec_regression, swizzle_of_the_same_vector) {
		vec3 v(1.f, 2.f, 3.f);
		v.set_swizzle<'z', 'x', 'y'>(v);
		EXPECT_EQ(v, vec3(2.f, 3.f, 1.f));
	}

	template<class T, class = void>
	struct is_less_comparable : std::false_type {};

	template<class T>
	struct is_less_comparable<T, std::void_t<decltype(std::declval<const T&>() < std::declval<const T&>())>> : std::true_type {};

	// an implicit conversion to a pointer compared addresses
	TEST(vec_regression, no_implicit_conversion_to_pointer) {
		static_assert(!is_less_comparable<vec3>::value && !is_less_comparable<mat3>::value);
		static_assert(!std::is_convertible_v<vec3, const float*> && !std::is_convertible_v<mat3, const float*>);
		static_assert(!std::is_constructible_v<bool, vec3> && !std::is_constructible_v<bool, mat3>);
		const vec3 v(1.f, 2.f, 3.f);
		EXPECT_EQ(static_cast<const float*>(v), v.data());
		const mat3 m = mat3::identity();
		EXPECT_EQ(static_cast<const float*>(m), m.data());
	}

	TEST(vec_regression, total_internal_reflection) {
		const vec2 normal(0.f, 1.f);
		EXPECT_EQ(refract(vec2(0.8f, -0.6f), normal, 1.5f), vec2());
		EXPECT_FALSE(refract(vec2(0.8f, -0.6f), normal, 1.2f).is_zero());
		const vec2 straight = refract(vec2(0.f, -1.f), normal, 1.5f);
		EXPECT_FLOAT_NEAR(straight[0], 0.f);
		EXPECT_FLOAT_NEAR(straight[1], -1.f);
	}

	TEST(vec_regression, one_scalar_fills_the_vector) {
		static_assert(!std::is_convertible_v<float, vec3> && !std::is_convertible_v<int, ivec2>);
		static_assert(std::is_constructible_v<vec3, float> && std::is_constructible_v<vec3, int>);
		constexpr vec3 filled(2.f);
		EXPECT_EQ(filled, vec3(2.f, 2.f, 2.f));
		EXPECT_EQ(vec3 { 3 }, vec3::fill(3.f));
		EXPECT_EQ(ivec4(1.9), ivec4::one());
		EXPECT_EQ(vec3(1.f, 2.f), vec3(1.f, 2.f, 0.f)); // two or more: the missing ones are zero
	}

	TEST(vec_regression, integer_division_by_zero) {
		EXPECT_EQ(ivec3(7, 8, 9) / ivec3(2, runtime_zero<int>(), 3), ivec3(3, 8, 3));
		EXPECT_EQ(ivec2(7, 8) / 0, ivec2(7, 8));
		EXPECT_EQ(mod(ivec3(7, 8, 9), ivec3(4, 0, 5)), ivec3(3, 8, 4));
		EXPECT_EQ(mod(ivec2(7, 8), 0), ivec2(7, 8));
		const vec2 divided = vec2(1.f, 2.f) / vec2(runtime_zero<float>(), 2.f); // like in IEEE 754
		EXPECT_EQ(divided, vec2(std::numeric_limits<float>::infinity(), 1.f));
	}

	TEST(vec_regression, stream_has_the_format_of_numbers) {
		std::ostringstream stream;
		stream << vec2(1e-7f, 2.5f) << vec<2, uint8_t>(uint8_t { 65 }, uint8_t { 1 });
		EXPECT_EQ(stream.str(), "[1e-07, 2.5][65, 1]");
		stream.str("");
		stream << std::fixed << std::setprecision(2) << vec2(1.f, 2.345f) << fquat(1.f, 2.f, 3.f, 4.f);
		EXPECT_EQ(stream.str(), "[1.00, 2.35](1.00, [2.00, 3.00, 4.00])");
	}

	template<class A, class B, class = void>
	struct can_multiply : std::false_type {};

	template<class A, class B>
	struct can_multiply<A, B, std::void_t<decltype(std::declval<const A&>() * std::declval<const B&>())>> : std::true_type {};

	TEST(vec_regression, size_changes_only_explicitly) {
		static_assert(!std::is_convertible_v<vec3, vec4> && std::is_constructible_v<vec4, vec3>);
		static_assert(!std::is_convertible_v<vec3, vec2> && std::is_constructible_v<vec2, vec3>);
		static_assert(!std::is_convertible_v<mat3, mat4> && std::is_constructible_v<mat4, mat3>);
		static_assert(!std::is_convertible_v<vec4, mat4> && std::is_constructible_v<mat4, vec4>);
		static_assert(std::is_convertible_v<ivec3, vec3> && std::is_convertible_v<imat3, mat3>); // only the type changes
		// w was 0, so a translation was skipped
		static_assert(!can_multiply<mat4, vec3>::value && can_multiply<mat4, vec4>::value);
		EXPECT_EQ(vec4(vec3(1.f, 2.f, 3.f)), vec4(1.f, 2.f, 3.f, 0.f));
		EXPECT_EQ(vec2(vec3(1.f, 2.f, 3.f)), vec2(1.f, 2.f));
	}

	TEST(vec_regression, small_angles) {
		const vec3 x(1.f, 0.f, 0.f);
			for (const float angle : { 1e-6f, 1e-4f, 1e-3f, 0.5f, 1.5f, 3.f, 3.1415f }) {
				EXPECT_NEAR(x.angle_between(vec3(std::cos(angle), std::sin(angle), 0.f)), angle, 1e-6f * (1.f + angle));
			}
		EXPECT_EQ(x.angle_between(x * 5.f), 0.f);
		EXPECT_FLOAT_EQ(x.angle_between(-x), pi_v<float>);
		EXPECT_EQ(ivec2(3, 0).angle_between(ivec2(-1, 0)), 3);
		EXPECT_EQ(x.angle_between(vec3()), 0.f);
	}
} // namespace mstd::test
