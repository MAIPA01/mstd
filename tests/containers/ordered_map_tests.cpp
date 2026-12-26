#include <gtest/gtest.h>
#include <cstdint>
#include <functional>
#include <iterator>
#include <memory>
#include <mstd/hash.hpp>
#include <mstd/ordered_map.hpp>
#include <pch.hpp>
#include <stdexcept>
#include <string>
#include <utility>
#include <vector>

namespace mstd::test {
	class ordered_map_test : public ::testing::Test {
	protected:
		mstd::ordered_map<std::string, int> map;
	};

	TEST_F(ordered_map_test, default_constructor) {
		EXPECT_TRUE(map.empty());
		EXPECT_EQ(map.size(), 0);
	}

	TEST_F(ordered_map_test, initializer_list_constructor) {
		mstd::ordered_map<std::string, int> m = {
			{ "one",   1 },
			 { "two",	2 },
			  { "three", 3 }
		};
		EXPECT_EQ(m.size(), 3);
		EXPECT_EQ(m["one"], 1);

		auto it = m.begin();
		EXPECT_EQ(it->first, "one");
		++it;
		EXPECT_EQ(it->first, "two");
	}

	TEST_F(ordered_map_test, insert_new_element) {
		map.insert(map.end(), { "key1", 100 });
		EXPECT_EQ(map.size(), 1);
		EXPECT_TRUE(map.contains("key1"));
		EXPECT_EQ(map["key1"], 100);
	}

	TEST_F(ordered_map_test, insert_existing_key_moves_element) {
		map = {
			{ "A", 1 },
			   { "B", 2 },
			  { "C", 3 }
		};

		map.insert(map.end(), { "A", 10 });

		EXPECT_EQ(map.size(), 3);
		EXPECT_EQ(map["A"], 10);

		auto it = map.begin();
		EXPECT_EQ(it->first, "B");
		EXPECT_EQ((++it)->first, "C");
		EXPECT_EQ((++it)->first, "A");
	}

	TEST_F(ordered_map_test, operator_square_brackets_inserts_missing_key) {
		int& value = map["new_key"];
		EXPECT_EQ(value, 0);
		EXPECT_EQ(map.size(), 1);

		value = 50;
		EXPECT_EQ(map["new_key"], 50);
	}

	TEST_F(ordered_map_test, erase_key) {
		map = {
			{ "X", 10 },
			{ "Y", 20 },
			{ "Z", 30 }
		};
		map.erase("Y");

		EXPECT_EQ(map.size(), 2);
		EXPECT_FALSE(map.contains("Y"));

		EXPECT_EQ(map["Z"], 30);
		auto it = map.begin();
		EXPECT_EQ(it->first, "X");
		EXPECT_EQ((++it)->first, "Z");
	}

	TEST_F(ordered_map_test, find_returns_correct_iterator) {
		map = {
			{ "target", 99 }
		};
		auto it = map.find("target");
		ASSERT_NE(it, map.end());
		EXPECT_EQ(it->second, 99);

		auto it_missing = map.find("ghost");
		EXPECT_EQ(it_missing, map.end());
	}

	TEST_F(ordered_map_test, equality_operator) {
		mstd::ordered_map<int, int> m1 = {
			{ 1, 10 },
			  { 2, 20 }
		};
		mstd::ordered_map<int, int> m2 = {
			{ 1, 10 },
			  { 2, 20 }
		};
		mstd::ordered_map<int, int> m3 = {
			{ 2, 20 },
			  { 1, 10 }
		};

		EXPECT_EQ(m1, m2);
		EXPECT_NE(m1, m3);
	}

	TEST_F(ordered_map_test, clear_removes_all) {
		map = {
			{ "A", 1 },
			   { "B", 2 }
		};
		map.clear();
		EXPECT_TRUE(map.empty());
		EXPECT_EQ(map.size(), 0);
		EXPECT_FALSE(map.contains("A"));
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
	TEST_F(ordered_map_test, non_copyable_value) {
		mstd::ordered_map<NonCopyableValue, NonCopyableValue> value_container;

		// EMPLACE
		{
			// auto test = NonCopyableValue(1);
			// value_container.emplace(value_container.cend(), NonCopyableValue(2), NonCopyableValue(2)); // is not copyable
			// value_container.emplace(value_container.cend(), NonCopyableValue(2), test); // is not copyable
			// value_container.emplace(value_container.cend(), NonCopyableValue(2), std::move(test)); // is not copyable
			// value_container.emplace(value_container.cend(), test, NonCopyableValue(1)); // is not copyable
			// value_container.emplace(value_container.cend(), test, test); // is not copyable
			// value_container.emplace(value_container.cend(), test, std::move(test)); // is not copyable
			// value_container.emplace(value_container.cend(), std::move(test), NonCopyableValue(1)); // is not copyable
			// value_container.emplace(value_container.cend(), std::move(test), test); // is not copyable
			// value_container.emplace(value_container.cend(), std::move(test), std::move(test)); // is not copyable
		}

		// EMPLACE BACK
		{
			// auto test = NonCopyableValue(1);
			// value_container.emplace_back(NonCopyableValue(2), NonCopyableValue(2)); // is not copyable
			// value_container.emplace_back(NonCopyableValue(2), test); // is not copyable
			// value_container.emplace_back(NonCopyableValue(2), std::move(test)); // is not copyable
			// value_container.emplace_back(test, NonCopyableValue(1)); // is not copyable
			// value_container.emplace_back(test, test); // is not copyable
			// value_container.emplace_back(test, std::move(test)); // is not copyable
			// value_container.emplace_back(std::move(test), NonCopyableValue(1)); // is not copyable
			// value_container.emplace_back(std::move(test), test); // is not copyable
			// value_container.emplace_back(std::move(test), std::move(test)); // is not copyable
		}

		// INSERT
		{
			// auto test = NonCopyableValue(1);
			// value_container.insert(value_container.cend(), std::make_pair(NonCopyableValue(2), NonCopyableValue(2))); // is not copyable
			// value_container.insert(value_container.cend(), std::make_pair(NonCopyableValue(2), test)); // is not copyable
			// value_container.insert(value_container.cend(), std::make_pair(NonCopyableValue(2), std::move(test))); // is not copyable
			// value_container.insert(value_container.cend(), std::make_pair(test, NonCopyableValue(1))); // is not copyable
			// value_container.insert(value_container.cend(), std::make_pair(test, test)); // is not copyable
			// value_container.insert(value_container.cend(), std::make_pair(test, std::move(test))); // is not copyable
			// value_container.insert(value_container.cend(), std::make_pair(std::move(test), NonCopyableValue(1))); // is not copyable
			// value_container.insert(value_container.cend(), std::make_pair(std::move(test), test)); // is not copyable
			// value_container.insert(value_container.cend(), std::make_pair(std::move(test), std::move(test))); // is not copyable
		}

		// INSERT BACK
		{
			// auto test = NonCopyableValue(1);
			// value_container.insert_back(std::make_pair(NonCopyableValue(2), NonCopyableValue(2))); // is not copyable
			// value_container.insert_back(std::make_pair(NonCopyableValue(2), test)); // is not copyable
			// value_container.insert_back(std::make_pair(NonCopyableValue(2), std::move(test))); // is not copyable
			// value_container.insert_back(std::make_pair(test, NonCopyableValue(1))); // is not copyable
			// value_container.insert_back(std::make_pair(test, test)); // is not copyable
			// value_container.insert_back(std::make_pair(test, std::move(test))); // is not copyable
			// value_container.insert_back(std::make_pair(std::move(test), NonCopyableValue(1))); // is not copyable
			// value_container.insert_back(std::make_pair(std::move(test), test)); // is not copyable
			// value_container.insert_back(std::make_pair(std::move(test), std::move(test))); // is not copyable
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
	TEST_F(ordered_map_test, non_movable_value) {
		mstd::ordered_map<NonMovableValue, NonMovableValue> value_container;

		// EMPLACE
		{
			auto test = NonMovableValue(1);
			value_container.emplace(value_container.cend(), NonMovableValue(2), NonMovableValue(2));
			// value_container.emplace(value_container.cend(), NonMovableValue(2), test); // is not movable
			value_container.emplace(value_container.cend(), NonMovableValue(2), std::move(test));
			// value_container.emplace(value_container.cend(), test, NonMovableValue(1)); // is not movable
			// value_container.emplace(value_container.cend(), test, test); // is not movable
			// value_container.emplace(value_container.cend(), test, std::move(test)); // is not movable
			value_container.emplace(value_container.cend(), std::move(test), NonMovableValue(1));
			// value_container.emplace(value_container.cend(), std::move(test), test); // is not movable
			value_container.emplace(value_container.cend(), std::move(test), std::move(test));
		}

		// EMPLACE BACK
		{
			auto test = NonMovableValue(1);
			value_container.emplace_back(NonMovableValue(2), NonMovableValue(2));
			// value_container.emplace_back(NonMovableValue(2), test); // is not movable
			value_container.emplace_back(NonMovableValue(2), std::move(test));
			// value_container.emplace_back(test, NonMovableValue(1)); // is not movable
			// value_container.emplace_back(test, test); // is not movable
			// value_container.emplace_back(test, std::move(test)); // is not movable
			value_container.emplace_back(std::move(test), NonMovableValue(1));
			// value_container.emplace_back(std::move(test), test); // is not movable
			value_container.emplace_back(std::move(test), std::move(test));
		}

		// INSERT
		{
			auto test = NonMovableValue(1);
			value_container.insert(value_container.cend(), std::make_pair(NonMovableValue(2), NonMovableValue(2)));
			value_container.insert(value_container.cend(), std::make_pair(NonMovableValue(2), test));
			value_container.insert(value_container.cend(), std::make_pair(NonMovableValue(2), std::move(test)));
			value_container.insert(value_container.cend(), std::make_pair(test, NonMovableValue(1)));
			value_container.insert(value_container.cend(), std::make_pair(test, test));
			value_container.insert(value_container.cend(), std::make_pair(test, std::move(test)));
			value_container.insert(value_container.cend(), std::make_pair(std::move(test), NonMovableValue(1)));
			value_container.insert(value_container.cend(), std::make_pair(std::move(test), test));
			value_container.insert(value_container.cend(), std::make_pair(std::move(test), std::move(test)));
		}

		// INSERT BACK
		{
			auto test = NonMovableValue(1);
			value_container.insert_back(std::make_pair(NonMovableValue(2), NonMovableValue(2)));
			value_container.insert_back(std::make_pair(NonMovableValue(2), test));
			value_container.insert_back(std::make_pair(NonMovableValue(2), std::move(test)));
			value_container.insert_back(std::make_pair(test, NonMovableValue(1)));
			value_container.insert_back(std::make_pair(test, test));
			value_container.insert_back(std::make_pair(test, std::move(test)));
			value_container.insert_back(std::make_pair(std::move(test), NonMovableValue(1)));
			value_container.insert_back(std::make_pair(std::move(test), test));
			value_container.insert_back(std::make_pair(std::move(test), std::move(test)));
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

	// erase gets a reference to the key of the erased pair itself
	TEST(ordered_map_regression, erase_by_own_key_reference) {
		ordered_map<std::string, int> map = {
			{ "a", 1 },
			   { "b", 2 },
			  { "c", 3 }
		};
		map.erase(map.begin()->first);
		map.erase(std::prev(map.end())->first);
		ASSERT_EQ(map.size(), 1);
		EXPECT_EQ(map.at("b"), 2);
		EXPECT_EQ(std::as_const(map)["b"], 2);
	}

#if _MSTD_HAS_GENERIC_UNORDERED_LOOKUP
	// with a transparent hash the lookup does not create a temporary std::string
	TEST(ordered_map_heterogeneous, string_view_lookup) {
		using map_type = ordered_map<std::string, int, string_hash, std::equal_to<>>;
		static_assert(has_transparent_lookup_v<std::unordered_map<std::string, size_t, string_hash, std::equal_to<>>>);

		map_type map = {
			{ "a", 1 },
			   { "b", 2 }
		};
		const std::string_view key = "b";
		EXPECT_TRUE(map.contains(key));
		EXPECT_EQ(map.at(key), 2);
		EXPECT_EQ(map.find(key)->second, 2);
		EXPECT_EQ(std::as_const(map).find(std::string_view("c")), map.cend());
		map.erase(std::string_view("a"));
		EXPECT_EQ(map.size(), 1);
		EXPECT_FALSE(map.contains(std::string_view("a")));
	}
#endif

	TEST(ordered_map_comparison, lexicographical) {
		const ordered_map<int, int> a = {
			{ 1, 1 },
			 { 2, 2 }
		};
		const ordered_map<int, int> b = {
			{ 1, 1 },
			 { 2, 3 }
		};
		const ordered_map<int, int> c = {
			{ 2, 2 },
			 { 1, 1 }
		};
		EXPECT_TRUE(a < b);
		EXPECT_TRUE(b < c);
		EXPECT_TRUE(c > a);
		EXPECT_TRUE(a <= a);
		EXPECT_FALSE(a < a);
	}

	TEST(ordered_map_comparison, equality_needs_the_same_order_and_pairs) {
		const ordered_map<int, int> a = {
			{ 1, 1 },
			 { 2, 2 }
		};
		EXPECT_TRUE(a == (ordered_map<int, int> {
							 { 1, 1 },
							   { 2, 2 }
		   }));
		EXPECT_FALSE(a == (ordered_map<int, int> {
							  { 2, 2 },
								 { 1, 1 }
		 }));
		EXPECT_FALSE(a == (ordered_map<int, int> {
							  { 1, 1 },
								 { 2, 3 }
		 }));
	}

	// debug builds stop at the assert (MSVC only reports it here, see test_environment.cpp), others throw
#if _MSTD_DEBUG_BUILD && !defined(_MSC_VER)
#define EXPECT_MISSING(expression, text) EXPECT_DEATH(std::ignore = (expression), text)
#else
#define EXPECT_MISSING(expression, text) EXPECT_THROW(std::ignore = (expression), std::out_of_range)
#endif

	TEST(ordered_map_test_missing, at_asserts_or_throws) {
		const ordered_map<int, int> map = {
			{ 1, 10 }
		};
		EXPECT_MISSING(map.at(2), "Key '2' not found");
		EXPECT_EQ(map.at(1), 10);
	}

	TEST(ordered_map_regression, existing_key_is_moved_before_where) {
		using map_type = ordered_map<int, int>;
		using pair	   = map_type::value_type;
		map_type map   = { pair(1, 1), pair(2, 2), pair(3, 3) };
		EXPECT_EQ(map.insert(map.find(3), pair(1, 10)), 10);
		EXPECT_TRUE(map == (map_type { pair(2, 2), pair(1, 10), pair(3, 3) }));
		map.insert(map.find(3), { pair(2, 20), pair(5, 5), pair(1, 1) });
		EXPECT_TRUE(map == (map_type { pair(2, 20), pair(5, 5), pair(1, 1), pair(3, 3) }));
		EXPECT_EQ(map.at(1), 1);
		EXPECT_EQ(map.at(5), 5);
	}

	TEST(ordered_map_regression, values_which_can_only_be_moved) {
		ordered_map<int, std::unique_ptr<int>> map;
		const int key = 1;
		map[key]	  = std::make_unique<int>(10);
		map[2]		  = std::make_unique<int>(20);
		map.emplace_back(key, std::make_unique<int>(11));
		const int first = 3;
		map.emplace(map.begin(), first, std::make_unique<int>(30));
		EXPECT_EQ(*map.at(1), 11);
		EXPECT_EQ(map.begin()->first, 3);
		EXPECT_EQ(map.size(), 3u);
	}

	TEST(ordered_map_regression, message_of_a_missing_key) {
		const ordered_map<std::string, int> map;
		EXPECT_MISSING(map.at("name"), "Key 'name' not found");
		EXPECT_MISSING(map["name"], "Key 'name' not found");
		// a key which cannot be formatted
		const ordered_map<std::unique_ptr<int>, int> pointers;
		EXPECT_MISSING(pointers.at(std::unique_ptr<int>()), "Key not found");
	}

	TEST(ordered_map_regression, insert_of_a_range_is_like_inserts_one_after_another) {
		uint32_t state	  = 7;
		const auto random = [&state](const uint32_t end) {
			state = (state * 1'664'525u) + 1'013'904'223u;
			return static_cast<int>((state >> 16u) % end);
		};
			for (int test = 0; test != 500; ++test) {
				ordered_map<int, int> map;
					for (int i = random(20); i != 0; --i) { map[random(30)] = i; }
				ordered_map<int, int> expected = map;
				std::vector<std::pair<int, int>> values;
					for (int i = random(20); i != 0; --i) { values.emplace_back(random(30), 100 + i); }

				const auto where = random(static_cast<uint32_t>(map.size()) + 1);
				map.insert(std::next(map.begin(), where), values.begin(), values.end());
				auto offset = where;
					for (const auto& value : values) {
						expected.insert(std::next(expected.begin(), offset), value);
						offset = static_cast<int>(std::distance(expected.begin(), expected.find(value.first))) + 1;
					}
				ASSERT_TRUE(map == expected);
					for (auto it = map.begin(); it != map.end(); ++it) { ASSERT_TRUE(map.find(it->first) == it); }
			}
	}

	// hashes are counted: indexes were recalculated after every element of the range
	TEST(ordered_map_regression, number_of_lookups) {
		static size_t hashes = 0;

		struct counting_hash {
			size_t operator()(const int value) const noexcept {
				++hashes;
				return std::hash<int>()(value);
			}
		};

		ordered_map<int, int, counting_hash> map;
			for (int i = 0; i != 1000; ++i) { map[i] = i; }
		std::vector<std::pair<int, int>> values;
			for (int i = 0; i != 1000; ++i) { values.emplace_back(-1 - i, i); }

		hashes = 0;
		map.insert(map.begin(), values.begin(), values.end());
		EXPECT_LE(hashes, 20'000u);
		hashes = 0;
			for (int i = 0; i != 100; ++i) { map.erase(map.begin()->first); }
		EXPECT_LE(hashes, 10'000u);
		EXPECT_EQ(map.size(), 1900u);
		EXPECT_EQ(map.find(500)->second, 500);
	}

	TEST(ordered_map_regression, pair_moved_from_the_same_map) {
		ordered_map<int, std::vector<int>> map;
		map[1] = { 1 };
		map[2] = { 2, 2 };
		map.insert(map.begin(), std::move(*map.find(2))); // a move of the pair to itself cleared the value
		EXPECT_EQ(map.begin()->first, 2);
		EXPECT_EQ(map.at(2).size(), 2u);
	}
} // namespace mstd::test
