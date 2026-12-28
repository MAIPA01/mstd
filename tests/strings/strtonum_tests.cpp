#include <fmt/format.h>
#include <gtest/gtest.h>
#include <cstdint>
#include <cstdlib>
#include <limits>
#include <mstd/strtonum.hpp>
#include <pch.hpp>
#include <string>
#include <string_view>
#include <type_traits>
#include <vector>

namespace mstd::test {
	TEST(str_num, hexadecimal_parsing) {
		int32_t val = 0;
		EXPECT_TRUE(strtonum("0x1F", val));
		EXPECT_EQ(val, 31);

		uint16_t uval = 0;
		EXPECT_TRUE(strtounum("0xFFFF", uval));
		EXPECT_EQ(uval, 65'535);
		EXPECT_FALSE(strtounum("0x10000", uval));
		EXPECT_EQ(uval, 65'535);

		EXPECT_TRUE(strtonum("0xabc", val));
		EXPECT_EQ(val, 2748);
	}

	TEST(str_num, octal_parsing) {
		int32_t val = 0;
		EXPECT_TRUE(strtonum("0c10", val));
		EXPECT_EQ(val, 8);

		EXPECT_TRUE(strtonum("0c77", val));
		EXPECT_EQ(val, 63);
	}

	TEST(str_num, binary_parsing) {
		uint8_t val = 0;
		EXPECT_TRUE(strtounum("0b1010", val));
		EXPECT_EQ(val, 10);

		EXPECT_TRUE(strtounum("0b11111111", val));
		EXPECT_EQ(val, 255);
	}

	TEST(str_num, decimal_with_signs) {
		int32_t val = 0;
		EXPECT_TRUE(strtonum("--10", val));
		EXPECT_EQ(val, 10);

		EXPECT_TRUE(strtonum("-+-5", val));
		EXPECT_EQ(val, 5);

		EXPECT_TRUE(strtonum("---5", val));
		EXPECT_EQ(val, -5);
	}

	TEST(str_num, overflow_protection) {
		uint8_t val = 0;
		EXPECT_FALSE(strtounum("256", val));
		EXPECT_FALSE(strtounum("0b100000000", val));

		int8_t sval = 0;
		EXPECT_FALSE(strtonum("0xFF", sval));
	}

	TEST(str_fp, basic_float_parsing) {
		double val = 0.0;
		EXPECT_TRUE(strtofp("123.45", val));
		EXPECT_NEAR(val, 123.45, 0.0001);

		float fval = 0.0f;
		EXPECT_TRUE(strtofp("-0.001", fval));
		EXPECT_NEAR(fval, -0.001f, 0.000001f);
	}

	TEST(str_fp, multiple_signs_float) {
		double val = 0.0;
		EXPECT_TRUE(strtofp("--1.5", val));
		EXPECT_EQ(val, 1.5);
	}

	TEST(str_fp, invalid_formats) {
		double val	 = 0.0;
		int32_t ival = 0;

		EXPECT_FALSE(strtofp(".", val));
		EXPECT_FALSE(strtonum("0x", ival));
		EXPECT_FALSE(strtonum("abc", ival));
		EXPECT_FALSE(strtonum("", ival));
	}

	TEST(str_num, limits_of_types) {
		uint32_t u32 = 0;
		EXPECT_TRUE(strtounum("0xFFFFFFFF", u32));
		EXPECT_EQ(u32, 0xFFFF'FFFFu);
		EXPECT_FALSE(strtounum("0x100000000", u32));
		EXPECT_TRUE(strtounum("0c37777777777", u32));
		EXPECT_EQ(u32, 0xFFFF'FFFFu);
		EXPECT_FALSE(strtounum("-1", u32));

		int8_t i8 = 0;
		EXPECT_TRUE(strtonum("-128", i8));
		EXPECT_EQ(i8, -128);
		EXPECT_TRUE(strtonum("127", i8));
		EXPECT_EQ(i8, 127);
		EXPECT_FALSE(strtonum("128", i8));
		EXPECT_FALSE(strtonum("-129", i8));
		EXPECT_TRUE(strtonum("0x7F", i8));
		EXPECT_EQ(i8, 127);

		int64_t i64 = 0;
		EXPECT_TRUE(strtonum("-9223372036854775808", i64));
		EXPECT_EQ(i64, std::numeric_limits<int64_t>::min());
		EXPECT_FALSE(strtonum("9223372036854775808", i64));
	}

	TEST(str_fp, fraction_only_and_invalid) {
		double val = 0.0;
		EXPECT_TRUE(strtofp(".5", val));
		EXPECT_DOUBLE_EQ(val, 0.5);
		EXPECT_TRUE(strtofp("-+-42", val));
		EXPECT_DOUBLE_EQ(val, 42.0);
		EXPECT_FALSE(strtofp("5.", val));
		EXPECT_FALSE(strtofp("1.2.3", val));
		EXPECT_FALSE(strtofp("1e5", val));
		EXPECT_DOUBLE_EQ(val, 42.0); // value is not changed on failure
#if _MSTD_HAS_CXX20
		static_assert([] {
			int num = 0;
			return strtonum("-0x10", num) == false && strtonum("-16", num) && num == -16;
		}());
#endif
	}

	// characters just before and after every range of digits, wrong prefixes and limits (value and result unchanged)
	TEST(str_num, characters_around_digits) {
		uint32_t number = 77;
			for (const std::string_view text :
			  { "", "+", "-1", "1/", "1:", "1@", "1[", "1`", "1{", "0x", "0xg", "0c8", "0b2", "0z1" }) {
				EXPECT_FALSE(strtounum(text, number)) << text;
				EXPECT_EQ(number, 77u) << text;
			}
			for (const std::string_view text : { "1x1", "0b1", "0", "0xG" }) { EXPECT_FALSE(strxtonum(text, number)) << text; }
			for (const std::string_view text : { "0x100000000", "4294967296", "42949672950" }) {
				EXPECT_FALSE(strtounum(text, number)) << text;
			}
		EXPECT_EQ(number, 77u);
		EXPECT_TRUE(strtounum("++012", number));
		EXPECT_EQ(number, 12u);
		EXPECT_TRUE(strxtonum("0xfF", number));
		EXPECT_EQ(number, 255u);

		int32_t signed_number = 77;
			for (const std::string_view text :
			  { "", "-", "+-", "-1:", "-2147483649", "2147483648", "99999999999", "0b", "0b2", "0c9", "0xx", "0z1" }) {
				EXPECT_FALSE(strtonum(text, signed_number)) << text;
			}
		EXPECT_EQ(signed_number, 77);
		EXPECT_TRUE(strtonum("-2147483648", signed_number));
		EXPECT_EQ(signed_number, std::numeric_limits<int32_t>::min());
		EXPECT_TRUE(strtonum("0c17", signed_number));
		EXPECT_EQ(signed_number, 15);
	}

	TEST(str_fp, characters_around_digits) {
		float number = 77.f;
			for (const std::string_view text : { "", "+", "-", "1.", "1/", "1:", "1.5:", "1.5/", "a" }) {
				EXPECT_FALSE(strtofp(text, number)) << text;
			}
		EXPECT_FLOAT_NEAR(number, 77.f);
		EXPECT_TRUE(strtofp("-+1.25", number));
		EXPECT_FLOAT_NEAR(number, -1.25f);
		EXPECT_TRUE(strtofp("0.5", number));
		EXPECT_FLOAT_NEAR(number, 0.5f);
		EXPECT_TRUE(strtofp("12", number));
		EXPECT_FLOAT_NEAR(number, 12.f);
	}

	// overloads which return expected: the number or the reason why there is none
	TEST(number_errors, integers) {
		EXPECT_EQ(strtonum<int>("-12"), -12);
		EXPECT_EQ(strtonum<int8_t>("0x7F"), 127);
		EXPECT_EQ(strtounum<uint32_t>("+7"), 7u);
		EXPECT_EQ(strxtonum<int>("0xfF"), 255);
		EXPECT_EQ(strctonum<int>("0c17"), 15);
		EXPECT_EQ(strbtonum<uint8_t>("0b101"), 5);
		static_assert(std::is_same_v<decltype(strtonum<int64_t>("")), expected<int64_t, number_error>>);

			for (const std::string_view text : { "", "-", "+-", "0x", "0c", "0b" }) {
				EXPECT_EQ(strtonum<int>(text), unexpected(number_error::Empty)) << text;
			}
			for (const std::string_view text :
			  { "a", "1a", "-a", "0xg", "0c8", "0b2", "0z1", "-0x1", " 1", "1 ", "99999999999a" }) {
				EXPECT_EQ(strtonum<int>(text), unexpected(number_error::InvalidCharacter)) << text;
			}
			for (const std::string_view text : { "2147483648", "-2147483649", "99999999999", "0x80000000", "0xFFFFFFFFFF" }) {
				EXPECT_EQ(strtonum<int>(text), unexpected(number_error::OutOfRange)) << text;
			}
		EXPECT_EQ(strtounum<uint8_t>("-1"), unexpected(number_error::InvalidCharacter));
		EXPECT_EQ(strtounum<uint8_t>("256"), unexpected(number_error::OutOfRange));
		EXPECT_EQ(strtounum<uint8_t>("256-"), unexpected(number_error::InvalidCharacter));
	}

	TEST(number_errors, prefixes) {
		EXPECT_EQ(strxtonum<int>(""), unexpected(number_error::Empty));
		EXPECT_EQ(strxtonum<int>("0x"), unexpected(number_error::Empty));
			for (const std::string_view text : { "0", "12", "x1", "1x1", "0b1", "0X1", "0xx" }) {
				EXPECT_EQ(strxtonum<int>(text), unexpected(number_error::InvalidCharacter)) << text;
			}
		EXPECT_EQ(strxtonum<uint8_t>("0x100"), unexpected(number_error::OutOfRange));
		EXPECT_EQ(strctonum<uint8_t>("0c400"), unexpected(number_error::OutOfRange));
		EXPECT_EQ(strctonum<int>("0x1"), unexpected(number_error::InvalidCharacter));
		EXPECT_EQ(strbtonum<int8_t>("0b10000000"), unexpected(number_error::OutOfRange));
		EXPECT_EQ(strbtonum<int>("0b"), unexpected(number_error::Empty));
	}

	TEST(number_errors, floating_points) {
		EXPECT_EQ(strtofp<float>("-1.25"), -1.25f);
		EXPECT_EQ(strtofp<double>(".5"), 0.5);
		EXPECT_EQ(strtofp<long double>("2"), 2.l);
			for (const std::string_view text : { "", "-", "+-" }) {
				EXPECT_EQ(strtofp<double>(text), unexpected(number_error::Empty)) << text;
			}
			for (const std::string_view text : { ".", "1.", "1.2.3", "1e5", "a", "1.5a", "inf" }) {
				EXPECT_EQ(strtofp<double>(text), unexpected(number_error::InvalidCharacter)) << text;
			}
		EXPECT_EQ(strtofp<float>("1" + std::string(60, '0')), unexpected(number_error::OutOfRange));
		EXPECT_EQ(strtofp<double>("-1" + std::string(400, '0') + ".5"), unexpected(number_error::OutOfRange));
		EXPECT_EQ(strtofp<double>(std::string(400, '9') + "a"), unexpected(number_error::InvalidCharacter));
	}

	TEST(number_errors, monadic_functions) {
		const auto parse_port = [](const std::string_view text) {
			return strtonum<int>(text).and_then([](const int port) -> expected<int, number_error> {
				if (port <= 0 || port > 65'535) { return unexpected(number_error::OutOfRange); }
			return port;
			});
		};
		EXPECT_EQ(parse_port("80"), 80);
		EXPECT_EQ(parse_port("70000"), unexpected(number_error::OutOfRange));
		EXPECT_EQ(parse_port("http").value_or(8080), 8080);
#if _MSTD_HAS_CXX20
		static_assert(strtonum<int>("-0x1") == unexpected(number_error::InvalidCharacter) && strtonum<int>("-16") == -16);
		static_assert(strtofp<double>("0.5") == 0.5 && strtounum<uint8_t>("300") == unexpected(number_error::OutOfRange));
#endif
	}

	TEST(strtofp_regression, correctly_rounded) {
		// linear congruential generator, the same numbers in every run
		uint64_t state	  = 1;
		const auto random = [&state](const uint64_t end) {
			state = (state * 6'364'136'223'846'793'005u) + 1'442'695'040'888'963'407u;
			return (state >> 33u) % end;
		};
			for (int i = 0; i != 20'000; ++i) {
				const std::string text = fmt::format("{}.{:06}", random(1000), random(1'000'000));
				double number		   = 0.;
				ASSERT_TRUE(strtofp(text, number));
				ASSERT_EQ(number, std::strtod(text.c_str(), nullptr)) << text;
				float number_f = 0.f;
				ASSERT_TRUE(strtofp(text.substr(0, 6), number_f));
				ASSERT_EQ(number_f, std::strtof(text.substr(0, 6).c_str(), nullptr)) << text;
			}
	}

	TEST(strtofp_regression, long_and_extreme_numbers) {
		double number						 = 0.;
		const std::vector<std::string> texts = { "3.14159265358979323846264338327950288", "0." + std::string(30, '0') + "12345",
			"1" + std::string(300, '0'), "123456789012345678901234567890.5", "9007199254740993" };
			for (const std::string& text : texts) {
				ASSERT_TRUE(strtofp(text, number)) << text;
				const double expected = std::strtod(text.c_str(), nullptr);
				// without std::from_chars of the standard library the last bits can be wrong
				EXPECT_NEAR(number / expected, 1., 1e-14) << text;
#if _MSTD_HAS_FLOAT_FROM_CHARS
				EXPECT_EQ(number, expected) << text;
#endif
			}

#if _MSTD_HAS_FLOAT_FROM_CHARS
		// the highest numbers fit
		constexpr double highest = std::numeric_limits<double>::max();
		EXPECT_TRUE(strtofp(fmt::format("{:f}", highest), number));
		EXPECT_EQ(number, highest);
		EXPECT_TRUE(strtofp("-17976931348623157" + std::string(292, '0'), number));
		EXPECT_EQ(number, -highest);
		EXPECT_FALSE(strtofp("17976931348623159" + std::string(292, '0'), number));
		float highest_f = 0.f;
		EXPECT_TRUE(strtofp(fmt::format("{:f}", std::numeric_limits<float>::max()), highest_f));
		EXPECT_EQ(highest_f, std::numeric_limits<float>::max());
#endif

		// too big numbers do not fit, too small ones are 0
		float small = 5.f;
		EXPECT_FALSE(strtofp("1" + std::string(60, '0'), small));
		EXPECT_FALSE(strtofp("-1" + std::string(400, '0') + ".5", number));
		EXPECT_EQ(small, 5.f);
		EXPECT_TRUE(strtofp("0." + std::string(400, '0') + "1", small));
		EXPECT_EQ(small, 0.f);
		EXPECT_TRUE(strtofp(std::string(400, '0') + "." + std::string(400, '0'), number));
		EXPECT_EQ(number, 0.);
		long double wide = 0.l;
		EXPECT_TRUE(strtofp("0.1", wide));
		EXPECT_EQ(wide, 0.1l);
	}

#if _MSTD_HAS_CXX20
	TEST(strtofp_regression, constant_evaluation) {
		constexpr auto parse = [](const std::string_view text) {
			double number = 0.;
			return strtofp(text, number) ? number : -1.;
		};
		static_assert(parse("123.456") == 123.456 && parse("-0.1") == -0.1 && parse("1.") == -1.);
		static_assert(parse("3.14159265358979323846264338327950288") > 3.14159);
		// too big numbers (it was not a constant expression)
		constexpr auto parse_float = [](const std::string_view text) {
			float number = 0.f;
			return strtofp(text, number);
		};
		static_assert(!parse_float("1000000000000000000000000000000000000000000000000000000000000"));
		static_assert(!parse_float("400000000000000000000000000000000000000"));
		static_assert(parse_float("300000000000000000000000000000000000000"));
		SUCCEED();
	}
#endif
} // namespace mstd::test
