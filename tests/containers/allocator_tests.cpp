#include <gtest/gtest.h>
#include <mstd/bimap.hpp>
#include <mstd/ordered_map.hpp>
#include <mstd/ordered_set.hpp>
#include <mstd/stable_vector.hpp>
#include <pch.hpp>

namespace mstd::test {
	// stateful allocator counting allocations of every rebound copy in one counter
	template<class T>
	struct counting_allocator {
		using value_type = T;

		size_t* count	 = nullptr;

		explicit counting_allocator(size_t* count) noexcept : count(count) {}

		template<class U>
		counting_allocator(const counting_allocator<U>& other) noexcept : count(other.count) {}

		T* allocate(const size_t n) {
			++*count;
			return std::allocator<T>().allocate(n);
		}

		void deallocate(T* ptr, const size_t n) noexcept { std::allocator<T>().deallocate(ptr, n); }

		template<class U>
		bool operator==(const counting_allocator<U>& other) const noexcept {
			return count == other.count;
		}

		template<class U>
		bool operator!=(const counting_allocator<U>& other) const noexcept {
			return count != other.count;
		}
	};

	using pair_allocator = counting_allocator<std::pair<int, std::string>>;

	// member types like in the STL containers
	static_assert(std::is_same_v<ordered_set<int>::allocator_type, std::allocator<int>>);
	static_assert(std::is_same_v<ordered_set<int>::key_type, int>);
	static_assert(std::is_same_v<ordered_set<int>::pointer, int*>);
	static_assert(std::is_same_v<ordered_map<int, float>::allocator_type, std::allocator<std::pair<int, float>>>);
	static_assert(std::is_same_v<ordered_map<int, float>::const_pointer, const std::pair<int, float>*>);
	static_assert(std::is_same_v<stable_vector<int>::allocator_type, std::allocator<int>>);
	static_assert(std::is_same_v<bimap<int, float>::allocator_type, std::allocator<std::pair<int, float>>>);
	static_assert(std::is_same_v<unordered_bimap<int, float>::size_type, size_t>);

	TEST(ContainersAllocatorTest, OrderedSet) {
		size_t count = 0;
		const counting_allocator<int> alloc(&count);
		ordered_set<int, std::hash<int>, std::equal_to<>, counting_allocator<int>> set({ 1, 2, 3 }, alloc);
		EXPECT_GT(count, 0);
		EXPECT_EQ(set.get_allocator(), alloc);
		EXPECT_EQ(set.hash_function()(1), std::hash<int>()(1));

		const decltype(set) copy(set, alloc);
		EXPECT_EQ(copy, set);
		EXPECT_EQ(copy.get_allocator(), alloc);
	}

	TEST(ContainersAllocatorTest, OrderedMap) {
		size_t count = 0;
		const pair_allocator alloc(&count);
		ordered_map<int, std::string, std::hash<int>, std::equal_to<>, pair_allocator> map(alloc);
		map[1] = "one";
		map[2] = "two";
		EXPECT_GT(count, 0);
		EXPECT_EQ(map.get_allocator(), alloc);
		EXPECT_TRUE(map.key_eq()(1, 1));

		const decltype(map) moved(std::move(map), alloc);
		EXPECT_EQ(moved.at(2), "two");
	}

	TEST(ContainersAllocatorTest, StableVector) {
		size_t count = 0;
		const counting_allocator<int> alloc(&count);
		stable_vector<int, counting_allocator<int>> vec(3, 7, alloc);
		EXPECT_GT(count, 0);
		EXPECT_EQ(vec.get_allocator(), alloc);
		vec.erase(1);
		EXPECT_EQ(vec[2], 7);
	}

	TEST(ContainersAllocatorTest, Bimaps) {
		size_t count = 0;
		const pair_allocator alloc(&count);

		bimap<int, std::string, std::less<>, std::less<>, pair_allocator> tree(
		  {
			  { 1, "one" }
		  },
		  alloc
		);
		unordered_bimap<int, std::string, std::hash<int>, std::equal_to<>, std::hash<std::string>, std::equal_to<>,
		  pair_allocator>
		  hashed(alloc);
		ordered_bimap<int, std::string, std::hash<int>, std::equal_to<>, std::hash<std::string>, std::equal_to<>, pair_allocator>
		  ordered(alloc);
		hashed.insert({ 2, "two" });
		ordered.insert({ 3, "three" });

		EXPECT_GT(count, 0);
		EXPECT_EQ(tree.get_allocator(), alloc);
		EXPECT_EQ(tree.at_value("one"), 1);
		EXPECT_EQ(hashed.at_value("two"), 2);
		EXPECT_EQ(ordered.at_value("three"), 3);
	}

	// keys and values of different types use their own hashes and comparisons
	TEST(ContainersAllocatorTest, BimapDifferentTypes) {
		unordered_bimap<std::string, int> hashed = {
			{ "one", 1 },
			 { "two", 2 }
		};
		ordered_bimap<std::string, int> ordered = {
			{ "one", 1 },
			 { "two", 2 }
		};
		bimap<std::string, int, std::less<std::string>, std::greater<int>> tree = {
			{ "one", 1 },
			 { "two", 2 }
		};
		EXPECT_EQ(hashed.at("two"), 2);
		EXPECT_EQ(ordered.at_value(1), "one");
		EXPECT_EQ(tree.at_value(2), "two");
	}
} // namespace mstd::test
