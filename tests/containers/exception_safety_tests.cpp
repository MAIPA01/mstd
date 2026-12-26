#include <gtest/gtest.h>
#include <iterator>
#include <mstd/bimap.hpp>
#include <mstd/ordered_map.hpp>
#include <mstd/ordered_set.hpp>
#include <new>
#include <pch.hpp>
#include <string>
#include <utility>
#include <vector>

// an allocation which fails in the middle of an operation must not leave the elements without their indexes
namespace mstd::test {
	namespace {
		// allocations left until std::bad_alloc, negative: no limit
		int allocations_left = -1;

		template<class T>
		class failing_allocator {
		public:
			using value_type			 = T;

			failing_allocator() noexcept = default;

			template<class U>
			failing_allocator(const failing_allocator<U>&) noexcept {} // NOLINT(google-explicit-constructor)

			T* allocate(const size_t count) {
					if (allocations_left == 0) { throw std::bad_alloc(); }
					if (allocations_left > 0) { --allocations_left; }
				return std::allocator<T>().allocate(count);
			}

			void deallocate(T* const ptr, const size_t count) noexcept { std::allocator<T>().deallocate(ptr, count); }

			template<class U>
			bool operator==(const failing_allocator<U>&) const noexcept {
				return true;
			}

			template<class U>
			bool operator!=(const failing_allocator<U>&) const noexcept {
				return false;
			}
		};

		using pair	   = std::pair<int, int>;
		using map_type = ordered_map<int, int, std::hash<int>, std::equal_to<>, failing_allocator<pair>>;
		using set_type = ordered_set<int, std::hash<int>, std::equal_to<>, failing_allocator<int>>;

		template<class Map>
		void check(const Map& map) {
			ASSERT_EQ(map.size(), static_cast<size_t>(std::distance(map.begin(), map.end())));
				for (auto it = map.begin(); it != map.end(); ++it) {
						if constexpr (std::is_same_v<Map, set_type>) { ASSERT_TRUE(map.find(*it) == it); }
						else { ASSERT_TRUE(map.find(it->first) == it); }
				}
		}

		// calls the operation on a copy of the container with 0, 1, ... successful allocations until it does not throw
		template<class Container, class Operation>
		void fail_every_allocation(const Container& container, const bool is_unchanged, const Operation& operation) {
			bool is_done = false;
				for (int count = 0; !is_done; ++count) {
					Container copy	 = container;
					allocations_left = count;
						try {
							operation(copy);
							is_done = true;
						}
						catch (const std::bad_alloc&) {
								if (is_unchanged) { EXPECT_TRUE(copy == container); }
						}
					allocations_left = -1;
					check(copy);
				}
		}
	} // namespace

	TEST(exception_safety, ordered_map) {
		map_type map;
			for (int i = 0; i != 13; ++i) { map[i] = i; }
		fail_every_allocation(map, true, [](map_type& copy) { copy.insert(std::next(copy.begin(), 3), pair(100, 1)); });
		fail_every_allocation(map, true, [](map_type& copy) { copy[100] = 1; });
		fail_every_allocation(map, false, [](map_type& copy) {
			const std::vector<pair> values = { pair(50, 1), pair(2, 20), pair(51, 2), pair(50, 3), pair(9, 90), pair(52, 4) };
			copy.insert(std::next(copy.begin(), 5), values.begin(), values.end());
		});
	}

	TEST(exception_safety, ordered_set) {
		set_type set;
			for (int i = 0; i != 13; ++i) { set.insert_back(i); }
		fail_every_allocation(set, true, [](set_type& copy) { copy.insert(std::next(copy.begin(), 3), 100); });
		fail_every_allocation(set, false, [](set_type& copy) { copy.insert(std::next(copy.begin(), 5), { 50, 2, 51, 50, 9 }); });
		// debug iterators of MSVC: std::vector(allocator) is noexcept, but it allocates, so the program would be terminated
#if !defined(_ITERATOR_DEBUG_LEVEL) || _ITERATOR_DEBUG_LEVEL == 0
		fail_every_allocation(set, true, [](set_type& copy) { copy = { 1, 2, 1, 3 }; });
#endif
	}

	TEST(exception_safety, bimap) {
		using bimap_type		= bimap<int, int, std::less<int>, std::less<int>, failing_allocator<pair>>;
		const bimap_type map	= { pair(1, 10), pair(2, 20), pair(3, 30), pair(4, 40) };
		const auto check_values = [](const bimap_type& copy) {
			for (const auto& [key, value] : copy) { ASSERT_EQ(copy.at_value(value), key); }
		};
			// a new pair, a new key, a new value, both used by other pairs
			for (const pair& value : { pair(5, 50), pair(5, 20), pair(3, 50), pair(4, 20), pair(2, 40) }) {
				fail_every_allocation(map, true, [&](bimap_type& copy) {
					try {
						copy.insert(value);
					}
					catch (...) {
						allocations_left = -1;
						check_values(copy);
						throw;
					}
				check_values(copy);
				EXPECT_EQ(copy.at(value.first), value.second);
				});
			}
	}
} // namespace mstd::test
