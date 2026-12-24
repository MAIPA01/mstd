#include <gtest/gtest.h>
#include <mstd/hash.hpp>
#include <mstd/ordered_set.hpp>
#include <pch.hpp>

namespace mstd::test {
	class ordered_set_test : public ::testing::Test {
	protected:
		mstd::ordered_set<int> set;
	};

	TEST_F(ordered_set_test, default_constructor_is_empty) {
		EXPECT_TRUE(set.empty());
		EXPECT_EQ(set.size(), 0);
	}

	TEST_F(ordered_set_test, initializer_list_constructor) {
		mstd::ordered_set<int> s = { 1, 2, 3, 2, 1 };
		EXPECT_EQ(s.size(), 3);

		std::vector<int> expected = { 3, 2, 1 };
		size_t i				  = 0;
			for (const auto& val : s) { EXPECT_EQ(val, expected[i++]); }
	}

	TEST_F(ordered_set_test, insert_new_elements) {
		set.insert(set.end(), 10);
		set.insert(set.end(), 20);
		set.insert(set.begin(), 5);

		EXPECT_EQ(set.size(), 3);
		auto it = set.begin();
		EXPECT_EQ(*it++, 5);
		EXPECT_EQ(*it++, 10);
		EXPECT_EQ(*it++, 20);
	}

	TEST_F(ordered_set_test, insert_existing_element_moves_it) {
		set = { 1, 2, 3, 4 };
		set.insert(set.end(), 2);

		EXPECT_EQ(set.size(), 4);
		std::vector<int> expected = { 1, 3, 4, 2 };
		size_t i				  = 0;
			for (const auto& val : set) { EXPECT_EQ(val, expected[i++]); }
	}

	TEST_F(ordered_set_test, erase_element) {
		set = { 10, 20, 30 };
		set.erase(20);

		EXPECT_EQ(set.size(), 2);
		EXPECT_FALSE(set.contains(20));
		EXPECT_EQ(*set.begin(), 10);
		EXPECT_EQ(*(++set.begin()), 30);
	}

	TEST_F(ordered_set_test, erase_non_existent_element) {
		set = { 1, 2 };
		set.erase(99);
		EXPECT_EQ(set.size(), 2);
	}

	TEST_F(ordered_set_test, find_and_contains) {
		set = { 100, 200, 300 };

		EXPECT_TRUE(set.contains(200));
		EXPECT_FALSE(set.contains(400));

		auto it = set.find(200);
		EXPECT_NE(it, set.end());
		EXPECT_EQ(*it, 200);

		auto it_missing = set.find(500);
		EXPECT_EQ(it_missing, set.end());
	}

	TEST_F(ordered_set_test, reverse_iterators) {
		set		 = { 1, 2, 3 };
		auto rit = set.rbegin();
		EXPECT_EQ(*rit++, 3);
		EXPECT_EQ(*rit++, 2);
		EXPECT_EQ(*rit++, 1);
		EXPECT_EQ(rit, set.rend());
	}

	TEST_F(ordered_set_test, equality_operators) {
		mstd::ordered_set<int> s1 = { 1, 2, 3 };
		mstd::ordered_set<int> s2 = { 1, 2, 3 };
		mstd::ordered_set<int> s3 = { 3, 2, 1 };

		EXPECT_EQ(s1, s2);
		EXPECT_NE(s1, s3);
	}

	TEST_F(ordered_set_test, clear) {
		set = { 1, 2, 3, 4, 5 };
		set.clear();
		EXPECT_TRUE(set.empty());
		EXPECT_EQ(set.size(), 0);
		EXPECT_FALSE(set.contains(1));
	}

	// internal linkage: other test files define a different type with the same name
	namespace {
		class NonCopyableValue {
		public:
			int value = 0;

			explicit NonCopyableValue(const int val) : value(val) {}

			NonCopyableValue(const NonCopyableValue&)			 = delete;
			NonCopyableValue(NonCopyableValue&&)				 = default;
			~NonCopyableValue()									 = default;

			NonCopyableValue& operator=(const NonCopyableValue&) = delete;
			NonCopyableValue& operator=(NonCopyableValue&&)		 = default;

			[[nodiscard]] bool operator==(const NonCopyableValue& other) const { return value == other.value; }
		};
	} // namespace
} // namespace mstd::test

template<>
struct std::hash<mstd::test::NonCopyableValue> {
	[[nodiscard]] size_t operator()(const mstd::test::NonCopyableValue& val) const noexcept {
		return ::std::hash<int>()(val.value);
	}
};

namespace mstd::test {
	TEST_F(ordered_set_test, non_copyable_value) {
		mstd::ordered_set<NonCopyableValue> value_container;

		// EMPLACE
		{
			// value_container.emplace(value_container.cend(), 1); // is not copyable

			ASSERT_TRUE(true);
		}

		// EMPLACE BACK
		{
			// value_container.emplace_back(2); // is not copyable

			ASSERT_TRUE(true);
		}

		// INSERT
		{
			// auto test = NonCopyableValue(3);
			// value_container.insert(value_container.cend(), NonCopyableValue(4)); // is not copyable
			// value_container.insert(value_container.cend(), test);							// is not copyable
			// value_container.insert(value_container.cend(), std::move(test)); // is not copyable

			// value_container.insert(value_container.cend(), { NonCopyableValue(3) });		// is not copyable
			// value_container.insert(value_container.cend(), { test });						// is not copyable
			// value_container.insert(value_container.cend(), { std::move(test) });			// is not copyable

			ASSERT_TRUE(true);
		}

		// INSERT BACK
		{
			// auto test = NonCopyableValue(5);
			// value_container.insert_back(NonCopyableValue(6)); // is not copyable
			// value_container.insert_back(test);							// is not copyable
			// value_container.insert_back(std::move(test)); // is not copyable

			// value_container.insert_back({ NonCopyableValue(3) });			// is not copyable
			// value_container.insert_back({ test });						// is not copyable
			// value_container.insert_back({ std::move(test) });				// is not copyable

			ASSERT_TRUE(true);
		}

		// ERASE
		{
			// auto test = NonCopyableValue(3);
			// value_container.erase(NonCopyableValue(4)); // is not copyable
			// value_container.erase(test); // is not copyable
			// value_container.erase(std::move(test)); // is not copyable

			ASSERT_TRUE(true);
		}

		// CONTAINS
		{
			auto test	= NonCopyableValue(3);
			std::ignore = value_container.contains(NonCopyableValue(4));
			std::ignore = value_container.contains(test);
			std::ignore = value_container.contains(std::move(test));

			ASSERT_TRUE(true);
		}

		// FIND
		{
			auto test	= NonCopyableValue(3);
			std::ignore = value_container.find(NonCopyableValue(4));
			std::ignore = value_container.find(test);
			std::ignore = value_container.find(std::move(test));

			ASSERT_TRUE(true);
		}
	}

	// internal linkage: other test files define a different type with the same name
	namespace {
		class NonMovableValue {
		public:
			int value = 0;

			explicit NonMovableValue(const int val) : value(val) {}

			NonMovableValue(const NonMovableValue&)			   = default;
			NonMovableValue(NonMovableValue&&)				   = delete;
			~NonMovableValue()								   = default;

			NonMovableValue& operator=(const NonMovableValue&) = default;
			NonMovableValue& operator=(NonMovableValue&&)	   = delete;

			[[nodiscard]] bool operator==(const NonMovableValue& other) const { return value == other.value; }
		};
	} // namespace
} // namespace mstd::test

template<>
struct std::hash<mstd::test::NonMovableValue> {
	[[nodiscard]] size_t operator()(const mstd::test::NonMovableValue& val) const noexcept {
		return ::std::hash<int>()(val.value);
	}
};

namespace mstd::test {
	TEST_F(ordered_set_test, non_movable_value) {
		mstd::ordered_set<NonMovableValue> value_container;

		// EMPLACE
		{
			// value_container.emplace(value_container.cend(), 1); // is not movable

			ASSERT_TRUE(true);
		}

		// EMPLACE BACK
		{
			// value_container.emplace_back(2); // is not movable

			ASSERT_TRUE(true);
		}

		// INSERT
		{
			// auto test = NonMovableValue(3);
			// value_container.insert(value_container.cend(), NonMovableValue(4)); // is not movable
			// value_container.insert(value_container.cend(), test);							// is not movable
			// value_container.insert(value_container.cend(), std::move(test)); // is not movable

			// value_container.insert(value_container.cend(), { NonMovableValue(3) });		// is not movable
			// value_container.insert(value_container.cend(), { test });						// is not movable
			// value_container.insert(value_container.cend(), { std::move(test) });			// is not movable

			ASSERT_TRUE(true);
		}

		// INSERT BACK
		{
			// auto test = NonMovableValue(5);
			// value_container.insert_back(NonMovableValue(6)); // is not movable
			// value_container.insert_back(test);							// is not movable
			// value_container.insert_back(std::move(test)); // is not movable

			// value_container.insert_back({ NonMovableValue(3) });			// is not movable
			// value_container.insert_back({ test });						// is not movable
			// value_container.insert_back({ std::move(test) });				// is not movable

			ASSERT_TRUE(true);
		}

		// ERASE
		{
			// auto test = NonMovableValue(3);
			// value_container.erase(NonMovableValue(4)); // is not movable
			// value_container.erase(test); // is not movable
			// value_container.erase(std::move(test)); // is not movable

			ASSERT_TRUE(true);
		}

		// CONTAINS
		{
			auto test	= NonMovableValue(3);
			std::ignore = value_container.contains(NonMovableValue(4));
			std::ignore = value_container.contains(test);
			std::ignore = value_container.contains(std::move(test));

			ASSERT_TRUE(true);
		}

		// FIND
		{
			auto test	= NonMovableValue(3);
			std::ignore = value_container.find(NonMovableValue(4));
			std::ignore = value_container.find(test);
			std::ignore = value_container.find(std::move(test));

			ASSERT_TRUE(true);
		}
	}

	TEST_F(ordered_set_test, emplace_existing_element_does_not_duplicate) {
		set = { 1, 2, 3 };
		set.emplace(set.cbegin(), 3);
		EXPECT_EQ(set.size(), 3);
		EXPECT_EQ(set[0], 3);
		EXPECT_EQ(set.find(3), set.begin());
		set.emplace_back(4);
		EXPECT_EQ(set.back(), 4);
		EXPECT_TRUE(set.contains(4));
	}

	// erase gets a reference to the erased element itself
	TEST(ordered_set_regression, erase_by_own_element_reference) {
		ordered_set<std::string> set = { "a", "b", "c" };
		set.erase(set.front());
		set.erase(set.back());
		ASSERT_EQ(set.size(), 1);
		EXPECT_EQ(set.front(), "b");
		EXPECT_TRUE(set.contains(std::string("b")));
	}

#if _MSTD_HAS_GENERIC_UNORDERED_LOOKUP
	TEST(ordered_set_heterogeneous, string_view_lookup) {
		ordered_set<std::string, string_hash, std::equal_to<>> set = { "a", "b" };
		EXPECT_TRUE(set.contains(std::string_view("a")));
		EXPECT_EQ(*set.find(std::string_view("b")), "b");
		set.erase(std::string_view("a"));
		EXPECT_EQ(set.size(), 1);
		EXPECT_FALSE(set.contains(std::string_view("a")));
	}
#endif

	// comparison is lexicographical in insertion order, like std::vector
	TEST(ordered_set_comparison, lexicographical) {
		const ordered_set<int> a = { 1, 2 }, b = { 1, 3 }, c = { 2, 1 }, d = { 1, 2, 0 };
		EXPECT_TRUE(a < b);
		EXPECT_TRUE(b < c);
		EXPECT_TRUE(a < d);
		EXPECT_TRUE(c > a);
		EXPECT_TRUE(a <= a);
		EXPECT_TRUE(a >= a);
		EXPECT_FALSE(a < a);
	}
} // namespace mstd::test
