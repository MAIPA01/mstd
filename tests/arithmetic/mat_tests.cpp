#include <gtest/gtest.h>
#include <cmath>
#include <cstdint>
#include <iomanip>
#include <mstd/mat.hpp>
#include <pch.hpp>
#include <sstream>
#include <type_traits>

namespace mstd::test {
	TEST(mat, dimensions_and_static_sizes) {
		using Mat3x2 = mat<3, 2, float>;
		EXPECT_EQ(Mat3x2::columns, 3);
		EXPECT_EQ(Mat3x2::rows, 2);
		EXPECT_EQ(Mat3x2::size, 6);
	}

	TEST(mat, default_constructor_is_zero) {
		mat<2, 2, int> m;
		EXPECT_TRUE(m.is_zero());
		EXPECT_EQ(m[0u][0u], 0);
		EXPECT_EQ(m[1u][1u], 0);
	}

	TEST(mat, initializer_constructor) {
		mat<2, 2, int> m(1, 2, 3, 4);
		EXPECT_EQ(m[0u][0u], 1);
		EXPECT_EQ(m[0u][1u], 2);
		EXPECT_EQ(m[1u][0u], 3);
		EXPECT_EQ(m[1u][1u], 4);
	}

	TEST(mat, column_and_element_access) {
		mat<3, 3, float> m = mat<3, 3, float>::identity();

		m[2u][0u]		   = 5.0f;
		EXPECT_EQ(m[2u][0u], 5.0f);

		mat<3, 3, float>::column_type col = { 10.f, 11.f, 12.f };
		m[1u]							  = col;
		EXPECT_EQ(m[1u][0u], 10.f);
		EXPECT_EQ(m[1u][1u], 11.f);
		EXPECT_EQ(m[1u][2u], 12.f);
	}

	TEST(mat, structured_bindings) {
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

	TEST(mat, square_mat_special) {
		auto identity = mat<4, 4, float>::identity();
		EXPECT_TRUE(identity.is_identity());
		EXPECT_FALSE(identity.is_zero());

		auto one = mat<3, 3, int>::one();
		EXPECT_TRUE(one.is_one());
	}

	TEST(mat, transpose) {
		mat<2, 3, int> m(1, 2, 3, 4, 5, 6);

		auto m_t = m.transposed();

		EXPECT_EQ(m_t.columns, 3);
		EXPECT_EQ(m_t.rows, 2);
		EXPECT_EQ(m_t[0u][0u], 1);
		EXPECT_EQ(m_t[0u][1u], 4);
		EXPECT_EQ(m_t[2u][1u], 6);
	}

	TEST(mat, sub_mat) {
		mat<3, 3, int> m(1, 2, 3, 4, 5, 6, 7, 8, 9);

		auto sub = m.get_sub_matrix(1, 1);

		EXPECT_EQ(sub[0u][0u], 1);
		EXPECT_EQ(sub[0u][1u], 3);
		EXPECT_EQ(sub[1u][0u], 7);
		EXPECT_EQ(sub[1u][1u], 9);
	}

	TEST(mat, transformations_4x4) {
		float angle = 3.14159265f / 2.0f;
		auto rot_z	= mat<4, 4, float>::rot_z(angle);

		EXPECT_NEAR(rot_z[0u][0u], 0.0f, 1e-6);
		EXPECT_NEAR(rot_z[0u][1u], 1.0f, 1e-6);

		auto trans = mat<4, 4, float>::translation({ 10.f, 20.f, 30.f });
		EXPECT_EQ(trans[3u][0u], 10.f);
		EXPECT_EQ(trans[3u][1u], 20.f);
		EXPECT_EQ(trans[3u][2u], 30.f);
	}

	TEST(mat, checks) {
		mat<2, 2, float> m = mat<2, 2, float>::zero();
		EXPECT_TRUE(m.is_zero());

		m[0u][0u] = 0.0001f;
		EXPECT_FALSE(m.is_zero());

		auto id = mat<2, 2, float>::fill_identity(5.0f);
		EXPECT_TRUE(id.is_identity_filled_with(5.0f));
	}

	TEST(mat, clamp) {
		mat<2, 2, int> m(-10, 20, 5, 0);
		m.clamp(0, 10);

		EXPECT_EQ(m[0u][0u], 0);
		EXPECT_EQ(m[0u][1u], 10);
		EXPECT_EQ(m[1u][0u], 5);
		EXPECT_EQ(m[1u][1u], 0);
	}

	TEST(mat, determinant_2x2) {
		mat<2, 2, float> m(2, 1, 4, 6);
		EXPECT_FLOAT_NEAR(m.determinant(), 8.0f);
	}

	TEST(mat, determinant_3x3) {
		mat<3, 3, float> m(1, 2, 3, 0, 1, 4, 5, 6, 0);
		// det = 1*(0-24) - 2*(0-20) + 3*(0-5) = -24 + 40 - 15 = 1
		EXPECT_FLOAT_NEAR(m.determinant(), 1.0f);
	}

	TEST(mat, determinant_4x4) {
		mat<4, 4, float> m = mat<4, 4, float>::identity();
		m[0u][0u]		   = 2.0f;
		EXPECT_FLOAT_NEAR(m.determinant(), 2.0f);
	}

	TEST(mat, invert_2x2) {
		mat<2, 2, float> m(4, 7, 2, 6);
		auto inv = m.inverted();
		auto res = m * inv;

		EXPECT_TRUE(res.is_identity());
	}

	TEST(mat, invert_3x3) {
		mat<3, 3, float> m(1, 0, 5, 2, 1, 6, 3, 4, 0);
		auto inv = m.inverted();
		auto res = m * inv;

			for (size_t x = 0; x < 3; ++x) {
					for (size_t y = 0; y < 3; ++y) { EXPECT_NEAR(res[x][y], x == y ? 1.0f : 0.0f, 1e-5); }
			}
	}

	TEST(mat, mat_multiplication) {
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

	TEST(mat, scalar_multiplication) {
		mat<2, 2, float> m(1, 2, 3, 4);
		auto res = m * 2.0f;
		EXPECT_EQ(res[0u][0u], 2.0f);
		EXPECT_EQ(res[1u][1u], 8.0f);
	}

	TEST(mat, mat_vec_multiplication) {
		mat<2, 2, float> m(1, 2, 3, 4);
		vec<2, float> v(10, 20);
		// [1 3] * [10] = [1*10 + 3*20] = [70]
		// [2 4]   [20]   [2*10 + 4*20]   [100]
		auto res = m * v;
		EXPECT_EQ(res[0u], 70.0f);
		EXPECT_EQ(res[1u], 100.0f);
	}

	TEST(mat, compare_operators) {
		mat<2, 2, float> m1(1, 2, 3, 4);
		mat<2, 2, float> m2(1, 2, 3, 4);
		mat<2, 2, float> m3(0, 2, 3, 4);

		EXPECT_TRUE(m1 == m2);
		EXPECT_FALSE(m1 == m3);
		EXPECT_TRUE(m1 != m3);
	}

	TEST(mat, memory_layout) {
		static_assert(sizeof(mat4) == 16 * sizeof(float));
		static_assert(sizeof(dmat2x3) == 6 * sizeof(double));
		static_assert(std::is_trivially_copyable_v<mat4>);

		const imat2 m(1, 2, 3, 4);
		// columns are contiguous (checked by the sizes above), the analyzer sees only the array of the first column
		// NOLINTBEGIN(clang-analyzer-security.ArrayBound)
		EXPECT_EQ(m.data()[3], 4);
		EXPECT_EQ(static_cast<const int*>(m)[2], 3);
		// NOLINTEND(clang-analyzer-security.ArrayBound)
	}

	TEST(mat, constructors) {
		const int flat[] = { 1, 2, 3, 4, 5 };
		const imat2 from_flat(flat);
		EXPECT_EQ(from_flat, imat2(1, 2, 3, 4));

		const imat2x3 from_partial(&flat[0], 4); // second column is filled partially
		EXPECT_EQ(from_partial, imat2x3(1, 2, 3, 4, 0, 0));

		const int table[2][3] = {
			{ 1, 2, 3 },
			{ 4, 5, 6 }
		};
		const imat2 from_table(table);
		EXPECT_EQ(from_table, imat2(1, 2, 4, 5));

		const imat2 from_columns(ivec2(1, 2), ivec2(3, 4));
		EXPECT_EQ(from_columns, imat2(1, 2, 3, 4));

		const ivec3 columns[] = { ivec3(1, 2, 3), ivec3(4, 5, 6) };
		EXPECT_EQ(imat2(columns), imat2(1, 2, 4, 5));

		const mat3 converted(imat2(1, 2, 3, 4));
		EXPECT_EQ(converted, mat3(1.f, 2.f, 0.f, 3.f, 4.f, 0.f, 0.f, 0.f, 1.f));
	}

	TEST(mat, edge_sizes) {
		const mat<1, 1, float> one(4.f);
		EXPECT_FLOAT_NEAR(one.determinant(), 4.f);
		EXPECT_FLOAT_NEAR(one.inverted()[0][0], 0.25f);

		const mat<1, 3, int> column(1, 2, 3);
		const mat<3, 1, int> row = column.transposed();
		EXPECT_EQ((row * column)[0][0], 14);
		EXPECT_EQ(column.get_sub_row_matrix(1), (mat<1, 2, int>(1, 3)));
	}

	TEST(mat, sub_row_and_column) {
		const imat3 m(1, 2, 3, 4, 5, 6, 7, 8, 9);
		EXPECT_EQ(m.get_sub_row_matrix(0), imat3x2(2, 3, 5, 6, 8, 9));
		EXPECT_EQ(m.get_sub_col_matrix(2), imat2x3(1, 2, 3, 4, 5, 6));
	}

	TEST(mat, determinant_and_inverse_4x4) {
		const dmat4 m(1., 2., 3., 4., 2., 5., 1., 3., 7., 1., 2., 3., 1., 1., 4., 9.);
		EXPECT_NEAR(m.determinant(), -360.0, 1e-9);
		EXPECT_TRUE((m * m.inverted()).is_identity());
		EXPECT_TRUE((m.inverted() * m).is_identity());
		EXPECT_TRUE((m / m).is_identity());

		const mat3 singular(1, 2, 3, 2, 4, 6, 1, 1, 1);
		EXPECT_FLOAT_NEAR(singular.determinant(), 0.f);
		EXPECT_TRUE(singular.inverted().is_zero());
	}

	TEST(mat, rotations) {
		const vec3 axis(1.f, -2.f, 0.5f);
		const auto from_axis = mat4::rot(axis, 1.2f);
		const auto from_quat = mat4::rot(fquat::rotation(axis, 1.2f));
			for (size_t x = 0; x != 4; ++x) {
					for (size_t y = 0; y != 4; ++y) { EXPECT_NEAR(from_axis[x][y], from_quat[x][y], 1e-5f); }
			}

		const auto rot_x = mat4::rot_x(0.4f), rot_y = mat4::rot_y(0.4f), rot_z = mat4::rot_z(0.4f);
		const auto axis_x = mat4::rot(vec3(1.f, 0.f, 0.f), 0.4f), axis_y = mat4::rot(vec3(0.f, 1.f, 0.f), 0.4f),
				   axis_z = mat4::rot(vec3(0.f, 0.f, 1.f), 0.4f);
			for (size_t x = 0; x != 4; ++x) {
					for (size_t y = 0; y != 4; ++y) {
						EXPECT_NEAR(rot_x[x][y], axis_x[x][y], 1e-6f);
						EXPECT_NEAR(rot_y[x][y], axis_y[x][y], 1e-6f);
						EXPECT_NEAR(rot_z[x][y], axis_z[x][y], 1e-6f);
					}
			}
		EXPECT_NEAR(from_axis.determinant(), 1.f, 1e-5f);

		// a zero axis: identity like for a quaternion, the matrix was scaled by the cosine
		EXPECT_EQ(mat4::rot(vec3(), 1.2f), mat4::identity());
		EXPECT_EQ(mat4::rot(fquat::rotation(vec3(), 1.2f)), mat4::identity());
	}

	TEST(mat, transform_points) {
		const vec4 point(1.f, 2.f, 3.f, 1.f);
		EXPECT_EQ(mat4::translation(vec3(1.f, 1.f, 1.f)) * point, vec4(2.f, 3.f, 4.f, 1.f));
		EXPECT_EQ(mat4::scale(vec3(2.f, 3.f, 4.f)) * point, vec4(2.f, 6.f, 12.f, 1.f));
		EXPECT_EQ(mat4::scale(2.f) * point, vec4(2.f, 4.f, 6.f, 1.f));
	}

	TEST(mat, view_and_projection) {
		const vec3 eye(1.f, 2.f, 3.f);
		const vec3 target(-2.f, 0.f, 1.f);
		const auto view			  = mat4::look_at(eye, target, vec3(0.f, 1.f, 0.f));

		// eye is the origin of view space and target lies on -z axis
		const vec4 eye_in_view	  = view * vec4(eye, 1.f);
		const vec4 target_in_view = view * vec4(target, 1.f);
		EXPECT_NEAR(eye_in_view.length(), 1.f, 1e-5f);
		EXPECT_NEAR(target_in_view.x(), 0.f, 1e-5f);
		EXPECT_NEAR(target_in_view.y(), 0.f, 1e-5f);
		EXPECT_NEAR(target_in_view.z(), -(target - eye).length(), 1e-5f);
		EXPECT_NEAR(view.determinant(), 1.f, 1e-5f);

		// near plane is mapped to -1 and far plane to 1
		const auto proj		  = mat4::perspective(1.f, 16.f / 9.f, 0.1f, 100.f);
		const vec4 near_point = proj * vec4(0.f, 0.f, -0.1f, 1.f);
		const vec4 far_point  = proj * vec4(0.f, 0.f, -100.f, 1.f);
		EXPECT_NEAR(near_point.z() / near_point.w(), -1.f, 1e-4f);
		EXPECT_NEAR(far_point.z() / far_point.w(), 1.f, 1e-4f);

		const auto ortho  = mat4::symmetric_orthographic(2.f, 1.f, 0.1f, 10.f);
		const vec4 corner = ortho * vec4(2.f, 1.f, -0.1f, 1.f);
			for (size_t i = 0; i != 4; ++i) { EXPECT_NEAR(corner[i], vec4(1.f, 1.f, -1.f, 1.f)[i], 1e-5f); }
	}

	TEST(mat, scalar_operators) {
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
	TEST(mat, multidimensional_subscript) {
		imat2 m(1, 2, 3, 4);
		m[1, 0] = 7;
		EXPECT_EQ(m[1][0], 7);
		EXPECT_EQ((m[0, 1]), 2);
	}
#endif

	TEST(mat, stream) {
		std::ostringstream oss;
		oss << imat2(1, 2, 30, 4);
		EXPECT_EQ(oss.str(), "/  1 30 \\\n\\  2  4 /");
	}

	TEST(mat, constructors_with_more_and_less_values) {
		const float values[] = { 1.f, 2.f, 3.f, 4.f, 5.f, 6.f };
		EXPECT_EQ(mat2(&values[0], 6), mat2(1.f, 2.f, 3.f, 4.f)); // the rest is ignored
		EXPECT_EQ(mat2(&values[0], 2), mat2(1.f, 2.f, 0.f, 0.f)); // missing columns are zero
		EXPECT_EQ(mat2(&values[0], 3), mat2(1.f, 2.f, 3.f, 0.f));

		EXPECT_EQ(mat2(&values[0], 1, 3), mat2(1.f, 2.f, 0.f, 0.f)); // a table with less columns
		EXPECT_EQ(mat2(&values[0], 3, 2), mat2(1.f, 2.f, 3.f, 4.f));

		const vec2 columns[] = { vec2(1.f, 2.f), vec2(3.f, 4.f), vec2(5.f, 6.f) };
		EXPECT_EQ(mat2(&columns[0], 1), mat2(1.f, 2.f, 0.f, 0.f));
		EXPECT_EQ(mat2(&columns[0], 3), mat2(1.f, 2.f, 3.f, 4.f));
	}

	TEST(mat, sub_column_from_the_middle) {
		const imat3 m(1, 2, 3, 4, 5, 6, 7, 8, 9);
		EXPECT_EQ(m.get_sub_col_matrix(0), imat2x3(4, 5, 6, 7, 8, 9));
		EXPECT_EQ(m.get_sub_col_matrix(1), imat2x3(1, 2, 3, 7, 8, 9));
	}

	TEST(mat, is_identity_filled_with) {
		EXPECT_TRUE(mat2(3.f, 0.f, 0.f, 3.f).is_identity_filled_with(3.f));
		EXPECT_FALSE(mat2(3.f, 0.f, 0.f, 3.f).is_identity_filled_with(2.f));
		EXPECT_FALSE(mat2(3.f, 1.f, 0.f, 3.f).is_identity_filled_with(3.f));
	}

	TEST(mat, frustum_directions_and_empty_ranges) {
		const mat4 forward = mat4::frustum(-1.f, 1.f, -1.f, 1.f, 1.f, 3.f);
		EXPECT_FLOAT_NEAR(forward[2][3], -1.f); // right-handed: the camera looks along -z
		// one swapped axis changes the direction of z, two swapped axes do not
		EXPECT_FLOAT_NEAR(mat4::frustum(1.f, -1.f, -1.f, 1.f, 1.f, 3.f)[2][3], 1.f);
		EXPECT_FLOAT_NEAR(mat4::frustum(-1.f, 1.f, 1.f, -1.f, 1.f, 3.f)[2][3], 1.f);
		EXPECT_FLOAT_NEAR(mat4::frustum(1.f, -1.f, 1.f, -1.f, 1.f, 3.f)[2][3], -1.f);

		// empty ranges give zeros, not infinities
		const mat4 empty = mat4::frustum(1.f, 1.f, 2.f, 2.f, 3.f, 3.f);
		EXPECT_FLOAT_NEAR(empty[0][0], 0.f);
		EXPECT_FLOAT_NEAR(empty[1][1], 0.f);
		EXPECT_FLOAT_NEAR(empty[2][2], 0.f);
	}

	TEST(mat, orthographic_directions_and_empty_ranges) {
		// the nearest point of the box is mapped to -1, the farthest to 1, whatever the direction of z is
		const mat4 forward = mat4::orthographic(-1.f, 1.f, -1.f, 1.f, 1.f, 3.f);
		EXPECT_FLOAT_NEAR((forward * vec4(0.f, 0.f, -1.f, 1.f)).z(), -1.f);
		EXPECT_FLOAT_NEAR((forward * vec4(0.f, 0.f, -3.f, 1.f)).z(), 1.f);
		const mat4 mirrored = mat4::orthographic(1.f, -1.f, -1.f, 1.f, 1.f, 3.f);
		EXPECT_FLOAT_NEAR((mirrored * vec4(0.f, 0.f, 1.f, 1.f)).z(), -1.f);
		EXPECT_FLOAT_NEAR((mirrored * vec4(0.f, 0.f, 3.f, 1.f)).z(), 1.f);
		EXPECT_FLOAT_NEAR((mat4::orthographic(-1.f, 1.f, 1.f, -1.f, 1.f, 3.f) * vec4(0.f, 0.f, 3.f, 1.f)).z(), 1.f);

		const mat4 empty = mat4::orthographic(1.f, 1.f, 2.f, 2.f, 3.f, 3.f);
		EXPECT_FLOAT_NEAR(empty[0][0], 0.f);
		EXPECT_FLOAT_NEAR(empty[1][1], 0.f);
		EXPECT_FLOAT_NEAR(empty[2][2], 0.f);
	}

	TEST(mat, perspective_field_of_view_and_directions) {
		const float half	  = std::tan(0.5f); // fov 1 radian
		// horizontal fov: x is scaled by the fov, vertical: y
		const mat4 horizontal = mat4::perspective(1.f, 2.f, 1.f, 3.f);
		EXPECT_FLOAT_NEAR(horizontal[0][0], 1.f / half);
		EXPECT_FLOAT_NEAR(horizontal[1][1], 2.f / half);
		const mat4 vertical = mat4::perspective(1.f, 2.f, 1.f, 3.f, true, true, false);
		EXPECT_FLOAT_NEAR(vertical[0][0], 0.5f / half);
		EXPECT_FLOAT_NEAR(vertical[1][1], 1.f / half);

		const mat4 left_down = mat4::perspective(1.f, 2.f, 1.f, 3.f, false, false);
		EXPECT_FLOAT_NEAR(left_down[0][0], -1.f / half);
		EXPECT_FLOAT_NEAR(left_down[1][1], -2.f / half);
		EXPECT_FLOAT_NEAR(mat4::perspective(1.f, 0.f, 1.f, 3.f)[1][1], 0.f); // zero aspect
	}

	TEST(mat, stream_with_many_rows) {
		std::ostringstream oss;
		oss << imat2x3(1, 2, 3, 4, 5, 6) << '\n' << mat<2, 1, int>(7, 8);
		EXPECT_EQ(oss.str(), "/ 1 4 \\\n| 2 5 |\n\\ 3 6 /\n[ 7 8 ]");
	}

	TEST(mat_regression, scalar_of_the_same_matrix) {
		mat2 m(2.f, 4.f, 6.f, 8.f);
		m /= m[0][0];
		EXPECT_EQ(m, mat2(1.f, 2.f, 3.f, 4.f));
		m *= m[0][1];
		EXPECT_EQ(m, mat2(2.f, 4.f, 6.f, 8.f));
		m += m[0][0];
		EXPECT_EQ(m, mat2(4.f, 6.f, 8.f, 10.f));
		m -= m[0][0];
		EXPECT_EQ(m, mat2(0.f, 2.f, 4.f, 6.f));
		m.clamp(m[0][1], m[1][0]);
		EXPECT_EQ(m, mat2(2.f, 2.f, 4.f, 4.f));
	}

	TEST(mat_regression, uniform_scale) {
		EXPECT_EQ(mat4::scale(2.f), mat4::scale(vec3(2.f, 2.f, 2.f)));
		EXPECT_EQ(mat4::scale(2.f) * vec4(1.f, 2.f, 3.f, 1.f), vec4(2.f, 4.f, 6.f, 1.f)); // w stays 1
		EXPECT_EQ(mat3::scale(3.f), mat3::scale(vec2(3.f)));
	}

	TEST(mat_regression, inverse_and_determinant_4x4) {
		// integers with the determinant 1 are exact
		const mat<4, 4, int> exact(1, 2, 3, 4, 0, 1, 5, 6, 0, 0, 1, 7, 0, 0, 0, 1);
		EXPECT_EQ(exact.determinant(), 1);
		EXPECT_TRUE((exact * exact.inverted() == mat<4, 4, int>::identity()));
		EXPECT_EQ((mat<4, 4, int>(2, 0, 1, 3, 1, 4, 0, 2, 3, 1, 5, 0, 0, 2, 1, 6).determinant()), 213);
		EXPECT_TRUE(mat4(1.f, 2.f, 3.f, 4.f, 2.f, 4.f, 6.f, 8.f).inverted() == mat4()); // singular

		uint32_t state	  = 3;
		const auto random = [&state] {
			state = (state * 1'664'525u) + 1'013'904'223u;
			return (static_cast<double>(state >> 16u) / 32'768.) - 1.;
		};
			for (int test = 0; test != 200; ++test) {
				dmat4 m;
					for (size_t x = 0; x != 4; ++x) {
							for (size_t y = 0; y != 4; ++y) { m[x][y] = random(); }
					}
				// Laplace expansion along the first column
				double det = 0.;
					for (size_t x = 0; x != 4; ++x) {
						det += (x % 2 == 0 ? 1. : -1.) * m[x][0] * m.get_sub_matrix(0, x).determinant();
					}
				ASSERT_NEAR(m.determinant(), det, 1e-12);
					if (std::abs(det) < 0.01) { continue; }
				const dmat4 product = m * m.inverted();
					for (size_t x = 0; x != 4; ++x) {
							for (size_t y = 0; y != 4; ++y) { ASSERT_NEAR(product[x][y], x == y ? 1. : 0., 1e-10); }
					}
			}
	}

	TEST(mat_regression, stream_has_the_format_of_numbers) {
		std::ostringstream stream;
		stream << std::fixed << std::setprecision(1) << mat2(1.f, 2.f, 3.25f, 14.f);
		EXPECT_EQ(stream.str(), "/  1.0  3.2 \\\n\\  2.0 14.0 /");
		stream.str("");
		stream << mat<1, 2, uint8_t>(uint8_t { 65 }, uint8_t { 1 });
		EXPECT_EQ(stream.str(), "/ 65 \\\n\\  1 /");
	}

	TEST(mat_regression, one_scalar_fills_the_diagonal) {
		static_assert(!std::is_convertible_v<float, mat4> && std::is_constructible_v<mat4, float> &&
					  std::is_constructible_v<mat4, int>);
		EXPECT_EQ(mat4(1.f), mat4::identity());
		EXPECT_EQ(mat3(2), mat3(2.f, 0.f, 0.f, 0.f, 2.f, 0.f, 0.f, 0.f, 2.f));
		EXPECT_EQ(mat2x3(3.f), mat2x3(3.f, 0.f, 0.f, 0.f, 3.f, 0.f)); // also not square, like in GLSL
		EXPECT_EQ(mat3x2(3.f), mat3x2(3.f, 0.f, 0.f, 3.f, 0.f, 0.f));
		EXPECT_EQ(mat2(1.f, 2.f), mat2(1.f, 2.f, 0.f, 0.f)); // two or more: column by column
#if _MSTD_HAS_CXX20
		static_assert(mat4(1.f) == mat4::identity());
#endif
	}

	TEST(mat_regression, bigger_matrix_is_filled_with_identity) {
		const mat3 rotation(1.f, 2.f, 3.f, 4.f, 5.f, 6.f, 7.f, 8.f, 9.f);
		EXPECT_EQ(mat4(rotation), mat4(1.f, 2.f, 3.f, 0.f, 4.f, 5.f, 6.f, 0.f, 7.f, 8.f, 9.f, 0.f, 0.f, 0.f, 0.f, 1.f));
		EXPECT_EQ(mat2(rotation), mat2(1.f, 2.f, 4.f, 5.f));
		EXPECT_EQ(mat2x3(mat3x2(1.f, 2.f, 3.f, 4.f, 5.f, 6.f)), mat2x3(1.f, 2.f, 0.f, 3.f, 4.f, 0.f));
		EXPECT_EQ(mat4x3(mat2(5.f)), mat4x3(5.f, 0.f, 0.f, 0.f, 5.f, 0.f, 0.f, 0.f, 1.f, 0.f, 0.f, 0.f));
	}

	TEST(mat_regression, orthographic_with_planes_behind_the_camera) {
		// near and far are macros of windows.h
		const auto depth = [](const float z_near, const float z_far, const float z) {
			return (mat4::orthographic(-1.f, 1.f, -1.f, 1.f, z_near, z_far) * vec4(0.f, 0.f, z, 1.f)).z();
		};
		EXPECT_FLOAT_NEAR(depth(-1.f, 1.f, 1.f), -1.f); // the depth was always 0
		EXPECT_FLOAT_NEAR(depth(-1.f, 1.f, -1.f), 1.f);
		EXPECT_FLOAT_NEAR(depth(-10.f, 10.f, 5.f), -0.5f);
		EXPECT_FLOAT_NEAR(depth(-1.f, 99.f, -49.f), 0.f);
		EXPECT_FLOAT_NEAR(depth(1.f, 3.f, -1.f), -1.f);
		EXPECT_FLOAT_NEAR(depth(1.f, 3.f, -3.f), 1.f);
	}
} // namespace mstd::test
