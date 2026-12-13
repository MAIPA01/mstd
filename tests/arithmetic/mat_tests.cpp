#include <gtest/gtest.h>
#include <mstd/mat.hpp>
#include <pch.hpp>
#include <sstream>

namespace mstd::test {
	TEST(ARITHMETIC_TESTS_MAT, DIMENSIONS_AND_STATIC_SIZES) {
		using Mat3x2 = mat<3, 2, float>;
		EXPECT_EQ(Mat3x2::columns, 3);
		EXPECT_EQ(Mat3x2::rows, 2);
		EXPECT_EQ(Mat3x2::size, 6);
	}

	TEST(ARITHMETIC_TESTS_MAT, DEFAULT_CONSTRUCTOR_IS_ZERO) {
		mat<2, 2, int> m;
		EXPECT_TRUE(m.is_zero());
		EXPECT_EQ(m[0u][0u], 0);
		EXPECT_EQ(m[1u][1u], 0);
	}

	TEST(ARITHMETIC_TESTS_MAT, INITIALIZER_CONSTRUCTOR) {
		mat<2, 2, int> m(1, 2, 3, 4);
		EXPECT_EQ(m[0u][0u], 1);
		EXPECT_EQ(m[0u][1u], 2);
		EXPECT_EQ(m[1u][0u], 3);
		EXPECT_EQ(m[1u][1u], 4);
	}

	TEST(ARITHMETIC_TESTS_MAT, COLUMN_AND_ELEMENT_ACCESS) {
		mat<3, 3, float> m = mat<3, 3, float>::identity();

		m[2u][0u]		   = 5.0f;
		EXPECT_EQ(m[2u][0u], 5.0f);

		mat<3, 3, float>::column_type col = { 10.f, 11.f, 12.f };
		m[1u]							  = col;
		EXPECT_EQ(m[1u][0u], 10.f);
		EXPECT_EQ(m[1u][1u], 11.f);
		EXPECT_EQ(m[1u][2u], 12.f);
	}

	TEST(ARITHMETIC_TESTS_MAT, STRUCTURED_BINDINGS) {
		static_assert(std::tuple_size_v<mat<3, 2, int>> == 3);
		static_assert(std::is_same_v<std::tuple_element_t<2, mat<3, 2, int>>, vec<2, int>>);

		mat<2, 2, int> m(1, 2, 3, 4);
		auto& [c0, c1] = m; // references to the columns
		EXPECT_EQ(c0, ivec2(1, 2));
		c1[0u] = 7;
		EXPECT_EQ(m[1u][0u], 7);

		const auto [x, y] = m.get<0>();
		EXPECT_EQ(x + y, 3);
	}

	TEST(ARITHMETIC_TESTS_MAT, SQUARE_MAT_SPECIAL) {
		auto identity = mat<4, 4, float>::identity();
		EXPECT_TRUE(identity.is_identity());
		EXPECT_FALSE(identity.is_zero());

		auto one = mat<3, 3, int>::one();
		EXPECT_TRUE(one.is_one());
	}

	TEST(ARITHMETIC_TESTS_MAT, TRANSPOSE) {
		mat<2, 3, int> m(1, 2, 3, 4, 5, 6);

		auto mT = m.transposed();

		EXPECT_EQ(mT.columns, 3);
		EXPECT_EQ(mT.rows, 2);
		EXPECT_EQ(mT[0u][0u], 1);
		EXPECT_EQ(mT[0u][1u], 4);
		EXPECT_EQ(mT[2u][1u], 6);
	}

	TEST(ARITHMETIC_TESTS_MAT, SUB_MAT) {
		mat<3, 3, int> m(1, 2, 3, 4, 5, 6, 7, 8, 9);

		auto sub = m.get_sub_matrix(1, 1);

		EXPECT_EQ(sub[0u][0u], 1);
		EXPECT_EQ(sub[0u][1u], 3);
		EXPECT_EQ(sub[1u][0u], 7);
		EXPECT_EQ(sub[1u][1u], 9);
	}

	TEST(ARITHMETIC_TESTS_MAT, TRANSFORMATIONS_4x4) {
		float angle = 3.14159265f / 2.0f;
		auto rotZ	= mat<4, 4, float>::rot_z(angle);

		EXPECT_NEAR(rotZ[0u][0u], 0.0f, 1e-6);
		EXPECT_NEAR(rotZ[0u][1u], 1.0f, 1e-6);

		auto trans = mat<4, 4, float>::translation({ 10.f, 20.f, 30.f });
		EXPECT_EQ(trans[3u][0u], 10.f);
		EXPECT_EQ(trans[3u][1u], 20.f);
		EXPECT_EQ(trans[3u][2u], 30.f);
	}

	TEST(ARITHMETIC_TESTS_MAT, CHECKS) {
		mat<2, 2, float> m = mat<2, 2, float>::zero();
		EXPECT_TRUE(m.is_zero());

		m[0u][0u] = 0.0001f;
		EXPECT_FALSE(m.is_zero());

		auto id = mat<2, 2, float>::fill_identity(5.0f);
		EXPECT_TRUE(id.is_identity_filled_with(5.0f));
	}

	TEST(ARITHMETIC_TESTS_MAT, CLAMP) {
		mat<2, 2, int> m(-10, 20, 5, 0);
		m.clamp(0, 10);

		EXPECT_EQ(m[0u][0u], 0);
		EXPECT_EQ(m[0u][1u], 10);
		EXPECT_EQ(m[1u][0u], 5);
		EXPECT_EQ(m[1u][1u], 0);
	}

	TEST(ARITHMETIC_TESTS_MAT, DETERMINANT_2x2) {
		mat<2, 2, float> m(2, 1, 4, 6);
		EXPECT_FLOAT_NEAR(m.determinant(), 8.0f);
	}

	TEST(ARITHMETIC_TESTS_MAT, DETERMINANT_3x3) {
		mat<3, 3, float> m(1, 2, 3, 0, 1, 4, 5, 6, 0);
		// det = 1*(0-24) - 2*(0-20) + 3*(0-5) = -24 + 40 - 15 = 1
		EXPECT_FLOAT_NEAR(m.determinant(), 1.0f);
	}

	TEST(ARITHMETIC_TESTS_MAT, DETERMINANT_4x4) {
		mat<4, 4, float> m = mat<4, 4, float>::identity();
		m[0u][0u]		   = 2.0f;
		EXPECT_FLOAT_NEAR(m.determinant(), 2.0f);
	}

	TEST(ARITHMETIC_TESTS_MAT, INVERT_2x2) {
		mat<2, 2, float> m(4, 7, 2, 6);
		auto inv = m.inverted();
		auto res = m * inv;

		EXPECT_TRUE(res.is_identity());
	}

	TEST(ARITHMETIC_TESTS_MAT, INVERT_3x3) {
		mat<3, 3, float> m(1, 0, 5, 2, 1, 6, 3, 4, 0);
		auto inv = m.inverted();
		auto res = m * inv;

			for (size_t x = 0; x < 3; ++x) {
					for (size_t y = 0; y < 3; ++y) { EXPECT_NEAR(res[x][y], x == y ? 1.0f : 0.0f, 1e-5); }
			}
	}

	TEST(ARITHMETIC_TESTS_MAT, MAT_MULTIPLICATION) {
		// [1 2] * [5 6] = [1*5+2*7 1*6+2*8] = [19 22]
		// [3 4]   [7 8]   [3*5+4*7 3*6+4*8]   [43 50]
		mat<2, 2, float> A(1, 3, 2, 4); // Col-major: [1,3], [2,4]
		mat<2, 2, float> B(5, 7, 6, 8); // Col-major: [5,7], [6,8]

		auto C = A * B;

		EXPECT_EQ(C[0u][0u], 19);
		EXPECT_EQ(C[1u][0u], 22);
		EXPECT_EQ(C[0u][1u], 43);
		EXPECT_EQ(C[1u][1u], 50);
	}

	TEST(ARITHMETIC_TESTS_MAT, SCALAR_MULTIPLICATION) {
		mat<2, 2, float> m(1, 2, 3, 4);
		auto res = m * 2.0f;
		EXPECT_EQ(res[0u][0u], 2.0f);
		EXPECT_EQ(res[1u][1u], 8.0f);
	}

	TEST(ARITHMETIC_TESTS_MAT, MAT_VEC_MULTIPLICATION) {
		mat<2, 2, float> m(1, 2, 3, 4);
		vec<2, float> v(10, 20);
		// [1 3] * [10] = [1*10 + 3*20] = [70]
		// [2 4]   [20]   [2*10 + 4*20]   [100]
		auto res = m * v;
		EXPECT_EQ(res[0u], 70.0f);
		EXPECT_EQ(res[1u], 100.0f);
	}

	TEST(ARITHMETIC_TESTS_MAT, COMPARE_OPERATORS) {
		mat<2, 2, float> m1(1, 2, 3, 4);
		mat<2, 2, float> m2(1, 2, 3, 4);
		mat<2, 2, float> m3(0, 2, 3, 4);

		EXPECT_TRUE(m1 == m2);
		EXPECT_FALSE(m1 == m3);
		EXPECT_TRUE(m1 != m3);
	}

	TEST(ARITHMETIC_TESTS_MAT, MEMORY_LAYOUT) {
		static_assert(sizeof(mat4) == 16 * sizeof(float));
		static_assert(sizeof(dmat2x3) == 6 * sizeof(double));
		static_assert(std::is_trivially_copyable_v<mat4>);

		const imat2 m(1, 2, 3, 4);
		EXPECT_EQ(m.data()[3], 4);
		EXPECT_EQ(static_cast<const int*>(m)[2], 3);
	}

	TEST(ARITHMETIC_TESTS_MAT, CONSTRUCTORS) {
		const int flat[] = { 1, 2, 3, 4, 5 };
		const imat2 fromFlat(flat);
		EXPECT_EQ(fromFlat, imat2(1, 2, 3, 4));

		const imat2x3 fromPartial(&flat[0], 4); // second column is filled partially
		EXPECT_EQ(fromPartial, imat2x3(1, 2, 3, 4, 0, 0));

		const int table[2][3] = {
			{ 1, 2, 3 },
			{ 4, 5, 6 }
		};
		const imat2 fromTable(table);
		EXPECT_EQ(fromTable, imat2(1, 2, 4, 5));

		const imat2 fromColumns(ivec2(1, 2), ivec2(3, 4));
		EXPECT_EQ(fromColumns, imat2(1, 2, 3, 4));

		const ivec3 columns[] = { ivec3(1, 2, 3), ivec3(4, 5, 6) };
		EXPECT_EQ(imat2(columns), imat2(1, 2, 4, 5));

		const mat3 converted(imat2(1, 2, 3, 4));
		EXPECT_EQ(converted, mat3(1.f, 2.f, 0.f, 3.f, 4.f, 0.f, 0.f, 0.f, 0.f));
	}

	TEST(ARITHMETIC_TESTS_MAT, EDGE_SIZES) {
		const mat<1, 1, float> one(4.f);
		EXPECT_FLOAT_NEAR(one.determinant(), 4.f);
		EXPECT_FLOAT_NEAR(one.inverted()[0][0], 0.25f);

		const mat<1, 3, int> column(1, 2, 3);
		const mat<3, 1, int> row = column.transposed();
		EXPECT_EQ((row * column)[0][0], 14);
		EXPECT_EQ(column.get_sub_row_matrix(1), (mat<1, 2, int>(1, 3)));
	}

	TEST(ARITHMETIC_TESTS_MAT, SUB_ROW_AND_COLUMN) {
		const imat3 m(1, 2, 3, 4, 5, 6, 7, 8, 9);
		EXPECT_EQ(m.get_sub_row_matrix(0), imat3x2(2, 3, 5, 6, 8, 9));
		EXPECT_EQ(m.get_sub_col_matrix(2), imat2x3(1, 2, 3, 4, 5, 6));
	}

	TEST(ARITHMETIC_TESTS_MAT, DETERMINANT_AND_INVERSE_4x4) {
		const dmat4 m(1., 2., 3., 4., 2., 5., 1., 3., 7., 1., 2., 3., 1., 1., 4., 9.);
		EXPECT_NEAR(m.determinant(), -360.0, 1e-9);
		EXPECT_TRUE((m * m.inverted()).is_identity());
		EXPECT_TRUE((m.inverted() * m).is_identity());
		EXPECT_TRUE((m / m).is_identity());

		const mat3 singular(1, 2, 3, 2, 4, 6, 1, 1, 1);
		EXPECT_FLOAT_NEAR(singular.determinant(), 0.f);
		EXPECT_TRUE(singular.inverted().is_zero());
	}

	TEST(ARITHMETIC_TESTS_MAT, ROTATIONS) {
		const vec3 axis(1.f, -2.f, 0.5f);
		const auto fromAxis = mat4::rot(axis, 1.2f);
		const auto fromQuat = mat4::rot(fquat::rotation(axis, 1.2f));
			for (size_t x = 0; x != 4; ++x) {
					for (size_t y = 0; y != 4; ++y) { EXPECT_NEAR(fromAxis[x][y], fromQuat[x][y], 1e-5f); }
			}

		const auto rotX = mat4::rot_x(0.4f), rotY = mat4::rot_y(0.4f), rotZ = mat4::rot_z(0.4f);
		const auto axisX = mat4::rot(vec3(1.f, 0.f, 0.f), 0.4f), axisY = mat4::rot(vec3(0.f, 1.f, 0.f), 0.4f),
				   axisZ = mat4::rot(vec3(0.f, 0.f, 1.f), 0.4f);
			for (size_t x = 0; x != 4; ++x) {
					for (size_t y = 0; y != 4; ++y) {
						EXPECT_NEAR(rotX[x][y], axisX[x][y], 1e-6f);
						EXPECT_NEAR(rotY[x][y], axisY[x][y], 1e-6f);
						EXPECT_NEAR(rotZ[x][y], axisZ[x][y], 1e-6f);
					}
			}
		EXPECT_NEAR(fromAxis.determinant(), 1.f, 1e-5f);
	}

	TEST(ARITHMETIC_TESTS_MAT, TRANSFORM_POINTS) {
		const vec4 point(1.f, 2.f, 3.f, 1.f);
		EXPECT_EQ(mat4::translation(vec3(1.f, 1.f, 1.f)) * point, vec4(2.f, 3.f, 4.f, 1.f));
		EXPECT_EQ(mat4::scale(vec3(2.f, 3.f, 4.f)) * point, vec4(2.f, 6.f, 12.f, 1.f));
		EXPECT_EQ(mat4::scale(2.f) * point, vec4(2.f, 4.f, 6.f, 2.f));
	}

	TEST(ARITHMETIC_TESTS_MAT, VIEW_AND_PROJECTION) {
		const vec3 eye(1.f, 2.f, 3.f);
		const vec3 target(-2.f, 0.f, 1.f);
		const auto view			= mat4::look_at(eye, target, vec3(0.f, 1.f, 0.f));

		// eye is the origin of view space and target lies on -z axis
		const vec4 eyeInView	= view * vec4(eye, 1.f);
		const vec4 targetInView = view * vec4(target, 1.f);
		EXPECT_NEAR(eyeInView.length(), 1.f, 1e-5f);
		EXPECT_NEAR(targetInView.x(), 0.f, 1e-5f);
		EXPECT_NEAR(targetInView.y(), 0.f, 1e-5f);
		EXPECT_NEAR(targetInView.z(), -(target - eye).length(), 1e-5f);
		EXPECT_NEAR(view.determinant(), 1.f, 1e-5f);

		// near plane is mapped to -1 and far plane to 1
		const auto proj		 = mat4::perspective(1.f, 16.f / 9.f, 0.1f, 100.f);
		const vec4 nearPoint = proj * vec4(0.f, 0.f, -0.1f, 1.f);
		const vec4 farPoint	 = proj * vec4(0.f, 0.f, -100.f, 1.f);
		EXPECT_NEAR(nearPoint.z() / nearPoint.w(), -1.f, 1e-4f);
		EXPECT_NEAR(farPoint.z() / farPoint.w(), 1.f, 1e-4f);

		const auto ortho  = mat4::symmetric_orthographic(2.f, 1.f, 0.1f, 10.f);
		const vec4 corner = ortho * vec4(2.f, 1.f, -0.1f, 1.f);
			for (size_t i = 0; i != 4; ++i) { EXPECT_NEAR(corner[i], vec4(1.f, 1.f, -1.f, 1.f)[i], 1e-5f); }
	}

	TEST(ARITHMETIC_TESTS_MAT, SCALAR_OPERATORS) {
		imat2 m(1, 2, 3, 4);
		EXPECT_EQ(m + 1, imat2(2, 3, 4, 5));
		EXPECT_EQ(m - 1, imat2(0, 1, 2, 3));
		EXPECT_EQ(2 * m, imat2(2, 4, 6, 8));
		EXPECT_EQ(m / 0, m); // division by zero leaves matrix unchanged
		EXPECT_EQ(-m, imat2(-1, -2, -3, -4));
		EXPECT_EQ(++m, imat2(2, 3, 4, 5));
		EXPECT_EQ(--m, imat2(1, 2, 3, 4));
		EXPECT_EQ(m.transpose(), imat2(1, 3, 2, 4));
	}

#if _MSTD_HAS_MULTIDIMENSIONAL_SUBSCRIPT
	TEST(ARITHMETIC_TESTS_MAT, MULTIDIMENSIONAL_SUBSCRIPT) {
		imat2 m(1, 2, 3, 4);
		m[1, 0] = 7;
		EXPECT_EQ(m[1][0], 7);
		EXPECT_EQ((m[0, 1]), 2);
	}
#endif

	TEST(ARITHMETIC_TESTS_MAT, STREAM) {
		std::ostringstream oss;
		oss << imat2(1, 2, 30, 4);
		EXPECT_EQ(oss.str(), "/  1 30 \\\n\\  2  4 /");
	}
} // namespace mstd::test