#include <gtest/gtest.h>
#include <mstd/bimap.hpp>
#include <pch.hpp>
#include <stdexcept>
#include <tuple>

namespace mstd::test {
	class bimap_test : public ::testing::Test {
	protected:
		mstd::unordered_bimap<std::string, int> bm;
	};

	TEST_F(bimap_test, iterator_range_based_for_loop) {
		bm.insert({ "One", 1 });
		bm.insert({ "Two", 2 });
		bm.insert({ "Three", 3 });

		std::vector<std::pair<std::string, int>> expected = {
			{ "One",   1 },
			 { "Two",	2 },
			  { "Three", 3 }
		};

		size_t i = 0;
			for (const auto& pair : bm) {
				ASSERT_LT(i, expected.size());
				EXPECT_EQ(pair.first, expected[i].first);
				EXPECT_EQ(pair.second, expected[i].second);
				i++;
			}
		EXPECT_EQ(i, 3);
	}

	TEST_F(bimap_test, const_iteration) {
		bm.insert({ "Alpha", 100 });
		const auto& c_bm = bm;

		auto it			 = c_bm.begin();
		EXPECT_EQ(it->first, "Alpha");
		EXPECT_EQ(it->second, 100);
	}

	TEST_F(bimap_test, conflict_resolution_complex) {
		bm.insert({ "A", 1 });
		bm.insert({ "B", 2 });

		bm.insert({ "C", 1 });

		EXPECT_EQ(bm.size(), 2);
		EXPECT_TRUE(bm.contains("C"));
		EXPECT_FALSE(bm.contains("A"));
		EXPECT_EQ(bm.at_value(1), "C");

		bm.insert({ "B", 3 });

		EXPECT_EQ(bm.size(), 2);
		EXPECT_EQ(bm.at("B"), 3);
		EXPECT_FALSE(bm.contains_value(2));
	}

	TEST_F(bimap_test, erase_consistency) {
		bm.insert({ "X", 1 });
		bm.insert({ "Y", 2 });
		bm.insert({ "Z", 3 });

		bm.erase("Y");

		EXPECT_EQ(bm.size(), 2);
		EXPECT_EQ(bm.at("Z"), 3);
		EXPECT_EQ(bm.at_value(3), "Z");

		auto it = bm.begin();
		EXPECT_EQ(it->first, "X");
		EXPECT_EQ((++it)->first, "Z");
	}

	TEST_F(bimap_test, equality) {
		mstd::unordered_bimap<int, int> bm1 = {
			{ 1, 10 },
			  { 2, 20 }
		};
		mstd::unordered_bimap<int, int> bm2 = {
			{ 1, 10 },
			  { 2, 20 }
		};

		EXPECT_TRUE(bm1 == bm2);

		bm1.clear();
		EXPECT_NE(bm1, bm2);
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
	TEST_F(bimap_test, non_copyable_value) {
		mstd::unordered_bimap<NonCopyableValue, NonCopyableValue> value_container;

		// EMPLACE
		{
			// auto test = NonCopyableValue(1);
			// value_container.emplace(NonCopyableValue(2), NonCopyableValue(2)); // is not copyable
			// value_container.emplace(NonCopyableValue(2), test); // is not copyable
			// value_container.emplace(NonCopyableValue(2), std::move(test)); // is not copyable
			// value_container.emplace(test, NonCopyableValue(1)); // is not copyable
			// value_container.emplace(test, test); // is not copyable
			// value_container.emplace(test, std::move(test)); // is not copyable
			// value_container.emplace(std::move(test), NonCopyableValue(1)); // is not copyable
			// value_container.emplace(std::move(test), test); // is not copyable
			// value_container.emplace(std::move(test), std::move(test)); // is not copyable
		}

		// INSERT
		{
			// auto test = NonCopyableValue(1);
			// value_container.insert(std::make_pair(NonCopyableValue(2), NonCopyableValue(2))); // is not copyable
			// value_container.insert(std::make_pair(NonCopyableValue(2), test)); // is not copyable
			// value_container.insert(std::make_pair(NonCopyableValue(2), std::move(test))); // is not copyable
			// value_container.insert(std::make_pair(test, NonCopyableValue(1))); // is not copyable
			// value_container.insert(std::make_pair(test, test)); // is not copyable
			// value_container.insert(std::make_pair(test, std::move(test))); // is not copyable
			// value_container.insert(std::make_pair(std::move(test), NonCopyableValue(1))); // is not copyable
			// value_container.insert(std::make_pair(std::move(test), test)); // is not copyable
			// value_container.insert(std::make_pair(std::move(test), std::move(test))); // is not copyable
		}

		// ERASE
		{
			// auto test = NonCopyableValue(1);
			// value_container.erase(NonCopyableValue(2)); // is not copyable
			// value_container.erase(test); // is not copyable
			// value_container.erase(std::move(test)); // is not copyable
		}

		// AT
		{
			// auto test = NonCopyableValue(1);
			// std::ignore = value_container.at(NonCopyableValue(2)); // cannot test because nothing was added
			// std::ignore = value_container.at(test); // cannot test because nothing was added
			// std::ignore = value_container.at(std::move(test)); // cannot test because nothing was added
		}

		// CONTAINS
		{
			auto test	= NonCopyableValue(1);
			std::ignore = value_container.contains(NonCopyableValue(2));
			std::ignore = value_container.contains(test);
			std::ignore = value_container.contains(std::move(test));
		}

		// FIND
		{
			auto test	= NonCopyableValue(1);
			std::ignore = value_container.find(NonCopyableValue(2));
			std::ignore = value_container.find(test);
			std::ignore = value_container.find(std::move(test));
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
	TEST_F(bimap_test, non_movable_value) {
		mstd::unordered_bimap<NonMovableValue, NonMovableValue> value_container;

		// EMPLACE
		{
			auto test = NonMovableValue(1);
			value_container.emplace(NonMovableValue(2), NonMovableValue(2));
			value_container.emplace(NonMovableValue(2), test); // is not movable
			value_container.emplace(NonMovableValue(2), std::move(test));
			value_container.emplace(test, NonMovableValue(1)); // is not movable
			value_container.emplace(test, test);			   // is not movable
			value_container.emplace(test, std::move(test));	   // is not movable
			value_container.emplace(std::move(test), NonMovableValue(1));
			value_container.emplace(std::move(test), test); // is not movable
			value_container.emplace(std::move(test), std::move(test));
		}

		// INSERT
		{
			auto test = NonMovableValue(1);
			value_container.insert(std::make_pair(NonMovableValue(2), NonMovableValue(2)));
			value_container.insert(std::make_pair(NonMovableValue(2), test));
			value_container.insert(std::make_pair(NonMovableValue(2), std::move(test)));
			value_container.insert(std::make_pair(test, NonMovableValue(1)));
			value_container.insert(std::make_pair(test, test));
			value_container.insert(std::make_pair(test, std::move(test)));
			value_container.insert(std::make_pair(std::move(test), NonMovableValue(1)));
			value_container.insert(std::make_pair(std::move(test), test));
			value_container.insert(std::make_pair(std::move(test), std::move(test)));
		}

		// ERASE
		{
			auto test = NonMovableValue(1);
			value_container.erase(NonMovableValue(2));
			value_container.erase(test);
			value_container.erase(std::move(test));
		}

		// CONTAINS
		{
			auto test	= NonMovableValue(1);
			std::ignore = value_container.contains(NonMovableValue(2));
			std::ignore = value_container.contains(test);
			std::ignore = value_container.contains(std::move(test));
		}

		// AT
		{
			// auto test = NonMovableValue(2);
			// std::ignore = value_container.at(NonMovableValue(2));
			// std::ignore = value_container.at(test);
			// std::ignore = value_container.at(std::move(test));
		}

		// FIND
		{
			auto test	= NonMovableValue(1);
			std::ignore = value_container.find(NonMovableValue(2));
			std::ignore = value_container.find(test);
			std::ignore = value_container.find(std::move(test));
		}
	}

	TEST_F(bimap_test, insert_replaces_pairs_with_same_key_and_same_value) {
		bm.insert({ "A", 1 });
		bm.insert({ "B", 2 });
		bm.insert({ "C", 3 });

		// conflicts with ("A", 1) by key and with ("C", 3) by value
		EXPECT_EQ(bm.insert({ "A", 3 }), 3);
		EXPECT_EQ(bm.size(), 2);
		EXPECT_EQ(bm.at("A"), 3);
		EXPECT_EQ(bm.at_value(3), "A");
		EXPECT_EQ(bm.at("B"), 2);
		EXPECT_FALSE(bm.contains("C"));
		EXPECT_FALSE(bm.contains_value(1));

		// indexes are still consistent
			for (const auto& [key, value] : bm) {
				EXPECT_EQ(bm.at(key), value);
				EXPECT_EQ(bm.at_value(value), key);
			}
	}

	TEST_F(bimap_test, subscript_and_ordered_bimap) {
		bm.insert({ "new", 5 });
		EXPECT_EQ(bm["new"], 5);
		static_assert(std::is_same_v<decltype(bm["new"]), const int&>, "values have to be read-only");

		mstd::ordered_bimap<int, std::string> ordered {
			{ 3, "c" },
			   { 1, "a" }
		};
		EXPECT_EQ(ordered.begin()->first, 3);
		EXPECT_EQ(ordered.at_value("a"), 1);

		mstd::bimap<int, int> tree {
			{ 1, 10 },
			  { 2, 20 }
		};
		tree.erase_value(10);
		EXPECT_FALSE(tree.contains(1));
		EXPECT_EQ(tree.find(2)->second, 20);
		EXPECT_EQ(tree.find_value(30), tree.end());
	}

	// erase gets a reference to the key/value of the erased pair itself
	TEST(bimap_regression, erase_by_own_reference) {
		bimap<std::string, std::string> map = {
			{ "a", "1" },
			 { "b", "2" },
			  { "c", "3" }
		};
		map.erase(map.begin()->first);
		map.erase_value(std::prev(map.end())->second);
		ASSERT_EQ(map.size(), 1);
		EXPECT_EQ(map.at("b"), "2");
		EXPECT_EQ(map.at_value("2"), "b");
		EXPECT_FALSE(map.contains("a") || map.contains_value("3"));
	}

	// bimap forwards the key to its maps, so the lookup is heterogeneous with transparent comparisons
	TEST(bimap_heterogeneous, transparent_map_lookup) {
		bimap<std::string, std::string, std::less<>, std::less<>> bm;
		bm.insert({ "one", "jeden" });
		bm.insert({ "two", "dwa" });

		const std::string_view key = "one", value = "dwa";
		EXPECT_TRUE(bm.contains(key));
		EXPECT_EQ(bm.at(key), "jeden");
		EXPECT_EQ(bm.find(key)->second, "jeden");
		EXPECT_TRUE(bm.contains_value(value));
		EXPECT_EQ(bm.at_value(value), "two");
		EXPECT_EQ(bm.find_value(value)->first, "two");
		bm.erase(key);
		bm.erase_value(value);
		EXPECT_TRUE(bm.empty());
	}

	TEST(bimap_comparison, lexicographical) {
		const bimap<int, int> a = {
			{ 1, 1 },
			 { 2, 2 }
		};
		const bimap<int, int> b = {
			{ 1, 1 },
			 { 2, 3 }
		};
		const bimap<int, int> c = {
			{ 2, 2 },
			 { 1, 1 }
		};
		EXPECT_TRUE(a < b);
		EXPECT_TRUE(b < c);
		EXPECT_TRUE(c > a);
		EXPECT_TRUE(a >= a);
		EXPECT_FALSE(a < a);
	}

	TEST(bimap_comparison, equality_needs_the_same_order_and_pairs) {
		const bimap<int, int> a = {
			{ 1, 1 },
			 { 2, 2 }
		};
		EXPECT_TRUE(a == (bimap<int, int> {
							 { 1, 1 },
							   { 2, 2 }
		   }));
		EXPECT_FALSE(a == (bimap<int, int> {
							  { 2, 2 },
								 { 1, 1 }
		 }));
		EXPECT_FALSE(a == (bimap<int, int> {
							  { 1, 1 },
								 { 2, 3 }
		 }));
		EXPECT_FALSE(a == (bimap<int, int> {
							  { 1, 1 }
		  }));
	}

	// debug builds stop at the assert (MSVC only reports it here, see test_environment.cpp), others throw
#if _MSTD_DEBUG_BUILD && !defined(_MSC_VER)
#define EXPECT_MISSING(expression, text) EXPECT_DEATH(std::ignore = (expression), text)
#else
#define EXPECT_MISSING(expression, text) EXPECT_THROW(std::ignore = (expression), std::out_of_range)
#endif

	TEST(bimap_test_missing, at_asserts_or_throws) {
		const bimap<int, std::string> map = {
			{ 1, "one" }
		};
		EXPECT_MISSING(map.at(2), "Key '2' not found");
		EXPECT_MISSING(map.at_value(std::string("two")), "Value 'two' not found");
		EXPECT_EQ(map.at(1), "one");
		EXPECT_EQ(map.at_value(std::string("one")), 1);
	}

	TEST(bimap_test_missing, erase_and_subscript) {
		bimap<int, std::string> map = {
			{ 1, "one" },
			 { 2, "two" }
		};
		map.erase(3);
		map.erase_value(std::string("three"));
		EXPECT_EQ(map.size(), 2u);
		EXPECT_EQ(map[1], "one");
		// not inserted: a default value could replace another pair
		EXPECT_MISSING(map[3], "Key '3' not found");
		EXPECT_EQ(map.size(), 2u);
		map.erase_value(std::string("two"));
		EXPECT_FALSE(map.contains(2));
	}

	TEST(bimap_regression, subscript_does_not_change_the_map) {
		bimap<std::string, int> map = {
			{ "a", 0 }
		};
		EXPECT_MISSING(map["b"], "Key 'b' not found");
		EXPECT_EQ(map["a"], 0);
		EXPECT_EQ(map.size(), 1u);
		EXPECT_EQ(map.at_value(0), "a");
	}
} // namespace mstd::test
