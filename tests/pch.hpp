#pragma once
#ifndef _MSTD_TESTS_PCH_HPP_
	#define _MSTD_TESTS_PCH_HPP_

	#include <gtest/gtest.h>
	#include <algorithm>
	#include <cmath>
	#include <string>
	#include <type_traits>
	#include <unordered_set>

namespace mstd::test {
	/// @brief Tolerance of float comparisons (relative, absolute for values smaller than 1).
	inline constexpr double float_tolerance = 1e-5;

	/// @brief gtest predicate: a and b differ by at most float_tolerance (results of libm differ between platforms, e.g.
	/// Apple returns 1e-8 instead of 0, so ULP based EXPECT_FLOAT_EQ is too strict).
	template<class A, class B>
	::testing::AssertionResult float_near(const char* aExpr, const char* bExpr, const A& a, const B& b) {
		const double da = static_cast<double>(a), db = static_cast<double>(b), diff = std::fabs(da - db);
			if (da == db || diff <= float_tolerance * std::max({ 1.0, std::fabs(da), std::fabs(db) })) {
				return ::testing::AssertionSuccess();
			}
		return ::testing::AssertionFailure() << aExpr << " and " << bExpr << " differ by " << diff << "\n  " << aExpr << " = "
											 << da << "\n  " << bExpr << " = " << db;
	}
} // namespace mstd::test

	// floats are compared with float_tolerance
	#define EXPECT_FLOAT_NEAR(a, b) EXPECT_PRED_FORMAT2(::mstd::test::float_near, a, b)
	#define ASSERT_FLOAT_NEAR(a, b) ASSERT_PRED_FORMAT2(::mstd::test::float_near, a, b)

#endif // MSTD_PCH_HPP