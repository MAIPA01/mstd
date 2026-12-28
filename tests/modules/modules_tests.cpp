#include <gtest/gtest.h>

#include <fmt/format.h>
#include <functional>
#include <string>
#include <string_view>

import mstd;

namespace module_enum_types { enum code : int { CODE_FIRST = 1000, CODE_LAST = 1001 }; } // namespace module_enum_types

// the variables of the module can be specialized
template<>
inline constexpr auto mstd::enum_min_num<module_enum_types::code> = module_enum_types::CODE_FIRST;
template<>
inline constexpr auto mstd::enum_max_num<module_enum_types::code> = module_enum_types::CODE_LAST;

namespace mstd::test {
	TEST(modules, arithmetic) {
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

	TEST(modules, containers_and_strings) {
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
		EXPECT_EQ(strtonum<int>("4a"), unexpected(number_error::InvalidCharacter));
		EXPECT_EQ(num, -42);
		EXPECT_EQ(trim("  mstd  "), "mstd");
	}

	TEST(modules, functions_and_events) {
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
		static_assert(std::is_same_v<decltype(view), function_view<int(int)>>);
#endif
		EXPECT_EQ(view(2), 3);
		EXPECT_EQ(make_function_view<&counter::add>(&c)(1), 2);
	}

	namespace module_enums {
		enum class access : uint8_t { None = 0, Read = 1, Write = 2, All = 3 };

		[[nodiscard]] constexpr std::string_view to_string(const access value) noexcept {
				switch (value) {
				case access::None:	return "None";
				case access::Read:	return "Read";
				case access::Write: return "Write";
				case access::All:	break;
				}
			return "UNKNOWN";
		}
	} // namespace module_enums

	TEST(modules, expected_and_unexpected) {
		const auto half = [](const int value) -> expected<int, std::string> {
			if (value % 2 != 0) { return unexpected("odd"); }
		return value / 2;
		};
		EXPECT_EQ(half(8).and_then(half), 2);
		EXPECT_EQ(half(3), unexpected(std::string("odd")));
		expected<void, int> error(unexpect, 1), success;
		swap(error, success);
		EXPECT_TRUE(error.has_value() && success.error() == 1);
	}

	TEST(modules, flags_and_enums) {
		using module_enums::access;
		const flags<access> value = flags<access>(access::Read) | access::Write;
		EXPECT_EQ(to_string(flags<access>(access::Write)), "Write");
		EXPECT_EQ(to_string(value), "All");
		// specializations of std::hash and fmt::formatter are reachable through the module
		EXPECT_EQ(std::hash<flags<access>>()(value), std::hash<flags<access>>()(access::Write | value));
		EXPECT_EQ(fmt::format("{}", value), "All");
		int count = 0;
			for (const auto bit : enum_range<access>) { count += static_cast<int>(bit); }
		EXPECT_EQ(count, 3);
		EXPECT_EQ(enum_size<module_enum_types::code>(), 2);
	}
} // namespace mstd::test
