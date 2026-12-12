#include <gtest/gtest.h>

#include <fmt/format.h>
#include <functional>
#include <string>

import mstd;

namespace mstd::test {
	TEST(MODULES_TESTS, ARITHMETIC) {
		constexpr vec3 a(1.f, 0.f, 0.f);
		const mat4 rot = mat4::rot_z(pi_v<float> / 2.f);
		const vec4 res = rot * vec4(a, 1.f);
		EXPECT_NEAR(res.x(), 0.f, 1e-6f);
		EXPECT_NEAR(res.y(), 1.f, 1e-6f);
		EXPECT_NEAR(a.cross(vec3(0.f, 1.f, 0.f)).z(), 1.f, 1e-6f);
		EXPECT_TRUE((imat2(1, 2, 3, 4) * imat2::identity()) == imat2(1, 2, 3, 4));

		uint8_t out = 0;
		EXPECT_TRUE(add_overflow(uint8_t(200), uint8_t(100), out));

		// specializations of std::hash and fmt::formatter are reachable through the module
		EXPECT_EQ(std::hash<ivec2>()(ivec2(1, 2)), std::hash<ivec2>()(ivec2(1, 2)));
		EXPECT_EQ(fmt::format("{}", ivec2(1, 2)), "[1, 2]");
	}

	TEST(MODULES_TESTS, CONTAINERS_AND_STRINGS) {
		ordered_map<std::string, int> map {
			{ "b", 2 },
			   { "a", 1 }
		};
		EXPECT_EQ(map.begin()->first, "b");

		stable_vector<int> values { 1, 2, 3 };
		values.erase(1);
		EXPECT_EQ(values[2], 3);

		int num = 0;
		EXPECT_TRUE(strtonum("-42", num));
		EXPECT_EQ(num, -42);
		EXPECT_EQ(trim("  mstd  "), "mstd");
	}

	TEST(MODULES_TESTS, FUNCTIONS_AND_EVENTS) {
		int sum = 0;
		event_handler<int> handler;
		handler += [&sum](int&& value) { sum += value; };
		handler(5);
		EXPECT_EQ(sum, 5);
		static_assert(is_same_function_v<void (*)(int), void(int)>);

		// member functions as template arguments and deduction guides through the module
		struct counter {
			int value = 1;

			int add(const int x) const { return value + x; }
		} c;

#if defined(__GNUC__) && !defined(__clang__)
		// GCC (14) does not find deduction guides of class templates merged from the global module fragments
		const function_view<int(int)> view(member<&counter::add>, c);
#else
		function_view view(member<&counter::add>, c);
		static_assert(std::is_same_v<decltype(view), function_view<int(int)> >);
#endif
		EXPECT_EQ(view(2), 3);
		EXPECT_EQ(make_function_view<&counter::add>(&c).get_parent(), static_cast<const void*>(&c));
	}
} // namespace mstd::test
