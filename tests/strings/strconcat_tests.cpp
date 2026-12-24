#include <gtest/gtest.h>
#include <mstd/strconcat.hpp>
#include <pch.hpp>

namespace mstd::test {
	TEST(string_concat, concat_to_existing_string) {
		std::string base = "Start: ";
		concat_to(base, std::string("Hello"), " ", 'A', "!");

		EXPECT_EQ(base, "Start: Hello A!");
	}

	TEST(string_concat, concat_new_string) {
		std::string result = concat("C++", " ", "Fold", " ", "Expressions");
		EXPECT_EQ(result, "C++ Fold Expressions");
	}

	TEST(string_concat, concat_efficiency) {
		std::string out;
		const char* part = "MeasureMe";

		concat_to(out, part, part, part);

		EXPECT_EQ(out, "MeasureMeMeasureMeMeasureMe");
		EXPECT_GE(out.capacity(), 27);
	}

	TEST(string_concat, mixed_types) {
		char arr[]		   = "Array";
		const char* ptr	   = "Pointer";
		std::string str	   = "StdString";
		char c			   = '!';

		std::string result = concat(arr, " ", ptr, " ", str, c);
		EXPECT_EQ(result, "Array Pointer StdString!");
	}

	TEST(strconcat_regression, null_pointer_is_an_empty_string) {
		const char* null = nullptr;
		EXPECT_EQ(concat("a", null, std::string("b"), 'c'), "abc");
	}

	TEST(strconcat_regression, capacity_grows_geometrically) {
		std::string text;
		size_t reallocations = 0;
			for (int i = 0; i != 10'000; ++i) {
				const size_t capacity = text.capacity();
				concat_to(text, "ab", 'c');
				reallocations += text.capacity() != capacity ? 1u : 0u;
			}
		EXPECT_LE(reallocations, 20u);
		EXPECT_EQ(text.size(), 30'000u);
	}

	TEST(strconcat_regression, signed_and_unsigned_characters) {
		const unsigned char text[]		   = { 'a', 'b', 0 };
		const signed char other[]		   = { 'c', 0 };
		const unsigned char* const pointer = text;
		const signed char* const null	   = nullptr;
		EXPECT_EQ(concat(text, other, pointer, null, static_cast<unsigned char>('d')), "abcabd");
	}
} // namespace mstd::test
