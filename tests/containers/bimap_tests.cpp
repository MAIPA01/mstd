#include <gtest/gtest.h>
#include <mstd/bimap.hpp>
#include <pch.hpp>

namespace mstd::test {
	class BimapTest : public ::testing::Test {
	protected:
		mstd::unordered_bimap<std::string, int> bm;
	};

	TEST_F(BimapTest, IteratorRangeBasedForLoop) {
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

	TEST_F(BimapTest, ConstIteration) {
		bm.insert({ "Alpha", 100 });
		const auto& c_bm = bm;

		auto it			 = c_bm.begin();
		EXPECT_EQ(it->first, "Alpha");
		EXPECT_EQ(it->second, 100);
	}

	TEST_F(BimapTest, ConflictResolutionComplex) {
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

	TEST_F(BimapTest, EraseConsistency) {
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

	TEST_F(BimapTest, Equality) {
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
	TEST_F(BimapTest, NonCopyableValue) {
		mstd::unordered_bimap<NonCopyableValue, NonCopyableValue> valueContainer;

		// EMPLACE
		{
			// auto test = NonCopyableValue(1);
			// valueContainer.emplace(NonCopyableValue(2), NonCopyableValue(2)); // is not copyable
			// valueContainer.emplace(NonCopyableValue(2), test); // is not copyable
			// valueContainer.emplace(NonCopyableValue(2), std::move(test)); // is not copyable
			// valueContainer.emplace(test, NonCopyableValue(1)); // is not copyable
			// valueContainer.emplace(test, test); // is not copyable
			// valueContainer.emplace(test, std::move(test)); // is not copyable
			// valueContainer.emplace(std::move(test), NonCopyableValue(1)); // is not copyable
			// valueContainer.emplace(std::move(test), test); // is not copyable
			// valueContainer.emplace(std::move(test), std::move(test)); // is not copyable
		}

		// INSERT
		{
			// auto test = NonCopyableValue(1);
			// valueContainer.insert(std::make_pair(NonCopyableValue(2), NonCopyableValue(2))); // is not copyable
			// valueContainer.insert(std::make_pair(NonCopyableValue(2), test)); // is not copyable
			// valueContainer.insert(std::make_pair(NonCopyableValue(2), std::move(test))); // is not copyable
			// valueContainer.insert(std::make_pair(test, NonCopyableValue(1))); // is not copyable
			// valueContainer.insert(std::make_pair(test, test)); // is not copyable
			// valueContainer.insert(std::make_pair(test, std::move(test))); // is not copyable
			// valueContainer.insert(std::make_pair(std::move(test), NonCopyableValue(1))); // is not copyable
			// valueContainer.insert(std::make_pair(std::move(test), test)); // is not copyable
			// valueContainer.insert(std::make_pair(std::move(test), std::move(test))); // is not copyable
		}

		// ERASE
		{
			// auto test = NonCopyableValue(1);
			// valueContainer.erase(NonCopyableValue(2)); // is not copyable
			// valueContainer.erase(test); // is not copyable
			// valueContainer.erase(std::move(test)); // is not copyable
		}

		// AT
		{
			// auto test = NonCopyableValue(1);
			// std::ignore = valueContainer.at(NonCopyableValue(2)); // cannot test because nothing was added
			// std::ignore = valueContainer.at(test); // cannot test because nothing was added
			// std::ignore = valueContainer.at(std::move(test)); // cannot test because nothing was added
		}

		// CONTAINS
		{
			auto test	= NonCopyableValue(1);
			std::ignore = valueContainer.contains(NonCopyableValue(2));
			std::ignore = valueContainer.contains(test);
			std::ignore = valueContainer.contains(std::move(test));
		}

		// FIND
		{
			auto test	= NonCopyableValue(1);
			std::ignore = valueContainer.find(NonCopyableValue(2));
			std::ignore = valueContainer.find(test);
			std::ignore = valueContainer.find(std::move(test));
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
	TEST_F(BimapTest, NonMovableValue) {
		mstd::unordered_bimap<NonMovableValue, NonMovableValue> valueContainer;

		// EMPLACE
		{
			auto test = NonMovableValue(1);
			valueContainer.emplace(NonMovableValue(2), NonMovableValue(2));
			valueContainer.emplace(NonMovableValue(2), test); // is not movable
			valueContainer.emplace(NonMovableValue(2), std::move(test));
			valueContainer.emplace(test, NonMovableValue(1)); // is not movable
			valueContainer.emplace(test, test);				  // is not movable
			valueContainer.emplace(test, std::move(test));	  // is not movable
			valueContainer.emplace(std::move(test), NonMovableValue(1));
			valueContainer.emplace(std::move(test), test); // is not movable
			valueContainer.emplace(std::move(test), std::move(test));
		}

		// INSERT
		{
			auto test = NonMovableValue(1);
			valueContainer.insert(std::make_pair(NonMovableValue(2), NonMovableValue(2)));
			valueContainer.insert(std::make_pair(NonMovableValue(2), test));
			valueContainer.insert(std::make_pair(NonMovableValue(2), std::move(test)));
			valueContainer.insert(std::make_pair(test, NonMovableValue(1)));
			valueContainer.insert(std::make_pair(test, test));
			valueContainer.insert(std::make_pair(test, std::move(test)));
			valueContainer.insert(std::make_pair(std::move(test), NonMovableValue(1)));
			valueContainer.insert(std::make_pair(std::move(test), test));
			valueContainer.insert(std::make_pair(std::move(test), std::move(test)));
		}

		// ERASE
		{
			auto test = NonMovableValue(1);
			valueContainer.erase(NonMovableValue(2));
			valueContainer.erase(test);
			valueContainer.erase(std::move(test));
		}

		// CONTAINS
		{
			auto test	= NonMovableValue(1);
			std::ignore = valueContainer.contains(NonMovableValue(2));
			std::ignore = valueContainer.contains(test);
			std::ignore = valueContainer.contains(std::move(test));
		}

		// AT
		{
			// auto test = NonMovableValue(2);
			// std::ignore = valueContainer.at(NonMovableValue(2));
			// std::ignore = valueContainer.at(test);
			// std::ignore = valueContainer.at(std::move(test));
		}

		// FIND
		{
			auto test	= NonMovableValue(1);
			std::ignore = valueContainer.find(NonMovableValue(2));
			std::ignore = valueContainer.find(test);
			std::ignore = valueContainer.find(std::move(test));
		}
	}

	TEST_F(BimapTest, InsertReplacesPairsWithSameKeyAndSameValue) {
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

	TEST_F(BimapTest, SubscriptAndOrderedBimap) {
		EXPECT_EQ(bm["new"], 0); // default constructed value is inserted
		EXPECT_TRUE(bm.contains_value(0));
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
	TEST(BimapRegressionTest, EraseByOwnReference) {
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

	// bimap forwards the key to its maps, so the lookup is heterogeneous when the Map template is
	template<class K, class V>
	using transparent_map = std::map<K, V, std::less<>>;

	TEST(BimapHeterogeneousTest, TransparentMapLookup) {
		bimap<std::string, std::string, transparent_map> bm;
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

	TEST(BimapComparisonTest, Lexicographical) {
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
} // namespace mstd::test
