#include <gtest/gtest.h>
#include <mstd/mstd.hpp>
#include <pch.hpp>
#include <type_traits>

// names of mstd in the global namespace must not change the code of other libraries: an operator| of every enum was also
// found for the enums of fmt and of the user
using namespace mstd; // NOLINT(google-build-using-namespace)

namespace { enum plain_bits { PlainRead = 1, PlainWrite = 2 }; } // namespace

TEST(using_namespace_mstd, operators_of_other_enums) {
	static_assert(std::is_same_v<decltype(PlainRead | PlainWrite), int>);
	const int both = PlainRead | PlainWrite;
	EXPECT_EQ(both, 3);
	EXPECT_EQ(fmt::format("{:>4}", 1), "   1");
}
