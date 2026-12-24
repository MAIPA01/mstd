#include <gtest/gtest.h>
#include <mstd/arithmetic.hpp>
#include <pch.hpp>
#include <unordered_map>
#include <unordered_set>

namespace mstd::test {
	TEST(arithmetic_format, vec_mat_quat) {
		EXPECT_EQ(fmt::format("{}", vec3(1.f, 2.5f, -3.f)), "[1, 2.5, -3]");
		EXPECT_EQ(fmt::format("{:.1f}", vec2(1.f, 2.f)), "[1.0, 2.0]");
		EXPECT_EQ(fmt::format("{:>3}", ivec2(1, 22)), "[  1,  22]");
		EXPECT_EQ(fmt::format("{}", cvec2('a', 'b')), "[97, 98]"); // like operator<<
		EXPECT_EQ(fmt::format("{}", bvec2(true, false)), "[true, false]");
		EXPECT_EQ(fmt::format("{}", imat2(1, 2, 3, 4)), "[[1, 3], [2, 4]]"); // rows of column-major matrix
		EXPECT_EQ(fmt::format("{:.1f}", mat2x3(1.f, 2.f, 3.f, 4.f, 5.f, 6.f)), "[[1.0, 4.0], [2.0, 5.0], [3.0, 6.0]]");
		EXPECT_EQ(fmt::format("{}", iquat(1, 2, 3, 4)), "(1, [2, 3, 4])");
		EXPECT_EQ(fmt::format("{:.1f}", fquat(1.f, vec3(0.f, 1.f, 0.f))), "(1.0, [0.0, 1.0, 0.0])");
	}

	TEST(arithmetic_hash, vec_mat_quat) {
		EXPECT_EQ(std::hash<vec3>()(vec3(1.f, 2.f, 3.f)), std::hash<vec3>()(vec3(1.f, 2.f, 3.f)));
		EXPECT_NE(std::hash<vec3>()(vec3(1.f, 2.f, 3.f)), std::hash<vec3>()(vec3(3.f, 2.f, 1.f)));
		EXPECT_NE(std::hash<imat2>()(imat2(1, 2, 3, 4)), std::hash<imat2>()(imat2(1, 3, 2, 4)));
		EXPECT_NE(std::hash<iquat>()(iquat(1, 2, 3, 4)), std::hash<iquat>()(iquat(4, 3, 2, 1)));

		std::unordered_map<ivec2, int> grid;
		grid[ivec2(1, 2)] = 3;
		grid[ivec2(2, 1)] = 4;
		EXPECT_EQ(grid.size(), 2);
		EXPECT_EQ(grid.at(ivec2(1, 2)), 3);
	}

	// hashes of close vectors were often equal (65 thousand different ones of a million)
	TEST(hash_regression, few_collisions_in_a_grid) {
		std::unordered_set<size_t> hashes;
			for (int x = 0; x != 300; ++x) {
					for (int y = 0; y != 300; ++y) { hashes.insert(std::hash<ivec2>()(ivec2(x, y))); }
			}
		EXPECT_GT(hashes.size(), 89'900u);
		EXPECT_NE(std::hash<ivec2>()(ivec2(1, 2)), std::hash<ivec2>()(ivec2(2, 1)));
		EXPECT_NE(std::hash<ivec2>()(ivec2(0, 0)), std::hash<ivec3>()(ivec3(0, 0, 0)));
	}
} // namespace mstd::test
