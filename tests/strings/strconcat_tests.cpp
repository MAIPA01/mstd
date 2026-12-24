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
} // namespace mstd::test
