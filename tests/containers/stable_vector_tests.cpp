#include <gtest/gtest.h>
#include <algorithm>
#include <iterator>
#include <limits>
#include <memory>
#include <mstd/stable_vector.hpp>
#include <pch.hpp>
#include <random>
#include <sstream>
#include <string>
#include <type_traits>
#include <utility>
#include <vector>

namespace mstd::test {

	class stable_vector_test : public ::testing::Test {
	protected:
		mstd::stable_vector<int> container;
	};

	TEST_F(stable_vector_test, default_constructor_is_empty) {
		EXPECT_TRUE(container.empty());
		EXPECT_EQ(container.size(), 0);
	}

	TEST_F(stable_vector_test, initializer_list_constructor) {
		mstd::stable_vector<int> c = { 10, 20, 30 };
		EXPECT_EQ(c.size(), 3);
		EXPECT_EQ(c.at(0), 10);
		EXPECT_EQ(c.at(2), 30);
		EXPECT_EQ(c.get_next_id(), 3);
	}

	TEST_F(stable_vector_test, resize_increases_size) {
		container.resize(5, 100);
		EXPECT_EQ(container.size(), 5);
		EXPECT_EQ(container[4], 100);
		EXPECT_TRUE(container.has_value(4));
	}

	TEST_F(stable_vector_test, push_back_adds_elements) {
		container.push_back(1);
		container.push_back(2);
		EXPECT_EQ(container.size(), 2);
		EXPECT_EQ(container.at(0), 1);
		EXPECT_EQ(container.at(1), 2);
	}

	TEST_F(stable_vector_test, insert_at_specific_id) {
		container.insert_at(5, 500);
		EXPECT_EQ(container.size(), 6);
		EXPECT_EQ(container.at(5), 500);
		EXPECT_TRUE(container.has_value(5));
		EXPECT_FALSE(container.has_value(2));
	}

	TEST_F(stable_vector_test, emplace_back_works) {
		struct Dummy {
			int a;
			std::string b;

			Dummy(const int x, const std::string& y) : a(x), b(y) {}
		};

		mstd::stable_vector<Dummy> c_dummy;
		c_dummy.emplace_back(42, "hello");
		EXPECT_EQ(c_dummy.at(0).a, 42);
		EXPECT_EQ(c_dummy.at(0).b, "hello");
	}

	TEST_F(stable_vector_test, erase_removes_element_and_swaps) {
		container				  = { 0, 1, 2, 3, 4 };
		const size_t initial_size = container.size();

		container.erase(1);

		EXPECT_EQ(container.size(), initial_size);
		EXPECT_FALSE(container.has_value(1));

		EXPECT_TRUE(container.has_value(0));
		EXPECT_TRUE(container.has_value(4));
	}

	TEST_F(stable_vector_test, front_and_back_access) {
		container = { 1, 2, 3 };
		EXPECT_EQ(container.front(), 1);
		EXPECT_EQ(container.front_id(), 0);
		EXPECT_EQ(container.back(), 3);
		EXPECT_EQ(container.back_id(), 2);
	}

	TEST_F(stable_vector_test, iteration_test) {
		container = { 10, 20, 30 };
		int sum	  = 0;
			for (auto it = container.begin(); it != container.end(); ++it) { sum += *it; }
		EXPECT_EQ(sum, 60);
	}

	TEST_F(stable_vector_test, mapping_consistency) {
		container.push_back(100); // ID 0
		container.push_back(200); // ID 1

		const auto it = container.begin();
		EXPECT_EQ(container.get_id(it), 0);

		const auto it2 = std::next(it);
		EXPECT_EQ(container.get_id(it2), 1);
	}

	TEST_F(stable_vector_test, equality_operator) {
		const mstd::stable_vector<int> c1 = { 1, 2 };
		mstd::stable_vector<int> c2		  = { 1, 2 };
		EXPECT_TRUE(c1 == c2);

		c2.push_back(3);
		EXPECT_TRUE(c1 != c2);
	}

	TEST_F(stable_vector_test, get_id_from_iterator) {
		EXPECT_EQ(container.get_next_id(), 0);
		container.push_back(10);	  // ID 0
		container.insert_at(10, 100); // ID 10
		EXPECT_EQ(container.get_next_id(), 2);
		container.push_back(20); // ID 2

		const auto it = container.begin();
		EXPECT_EQ(container.get_id(it), 0);

		auto it_last = std::prev(container.end());
		EXPECT_EQ(*it_last, 20);
		EXPECT_EQ(container.get_id(2), 2);
		EXPECT_EQ(container.get_id(it_last), 2);

		EXPECT_EQ(container.get_next_id(), 3);
		container.insert(22); // ID 3

		it_last = std::prev(container.end());
		EXPECT_EQ(*it_last, 22);
		EXPECT_EQ(container.get_id(it_last), 3);
		EXPECT_EQ(container.get_id(3), 3);
	}

	TEST_F(stable_vector_test, has_value_via_iterator) {
		container	  = { 10, 20, 30 }; // ID: 0, 1, 2

		const auto it = container.begin();
		EXPECT_TRUE(container.has_value(it));

		container.erase(0); // Usuwamy element pod ID 0

		const auto it_new = container.begin();
		EXPECT_TRUE(container.has_value(it_new));
		EXPECT_EQ(*it_new, 30);
	}

	TEST_F(stable_vector_test, has_value_via_const_iterator) {
		const mstd::stable_vector<int> const_container = { 100, 200 };

		const auto cit								   = const_container.cbegin();
		EXPECT_TRUE(const_container.has_value(cit));

		EXPECT_EQ(const_container.get_id(cit), 0);
	}

	TEST_F(stable_vector_test, get_id_throws_or_asserts_on_end_iterator) {
#if _MSTD_DEBUG_BUILD
		EXPECT_DEATH(std::ignore = container.get_id(container.end()), "Pos out of bounds");
#endif
	}

	TEST_F(stable_vector_test, erase_in_loop_using_ids) {
			for (int i = 0; i < 6; ++i) { container.push_back(i * 10); }

			for (size_t id = 0; id < 6; id += 2) { container.erase(id); }

		EXPECT_FALSE(container.has_value(0));
		EXPECT_TRUE(container.has_value(1));
		EXPECT_FALSE(container.has_value(2));
		EXPECT_TRUE(container.has_value(3));

		EXPECT_EQ(container.at(1), 10);
		EXPECT_EQ(container.at(3), 30);
		EXPECT_EQ(container.at(5), 50);
	}

	TEST_F(stable_vector_test, emplace_back_and_erase) {
		EXPECT_EQ(container.size(), 0);

		container.emplace_back(0);
		EXPECT_TRUE(container.has_value(0));
		EXPECT_EQ(container.get_next_id(), 1);
		EXPECT_EQ(container.size(), 1);

		container.emplace_back(0);
		EXPECT_TRUE(container.has_value(1));
		EXPECT_EQ(container.get_next_id(), 2);
		EXPECT_EQ(container.size(), 2);

		container.emplace_back(0);
		EXPECT_TRUE(container.has_value(2));
		EXPECT_EQ(container.get_next_id(), 3);
		EXPECT_EQ(container.size(), 3);

		container.emplace_back(0);
		EXPECT_TRUE(container.has_value(3));
		EXPECT_EQ(container.get_next_id(), 4);
		EXPECT_EQ(container.size(), 4);

		container.emplace_back(0);
		EXPECT_TRUE(container.has_value(4));
		EXPECT_EQ(container.get_next_id(), 5);
		EXPECT_EQ(container.size(), 5);

		// ADD 5
		container.emplace_back(0);
		EXPECT_TRUE(container.has_value(5));
		EXPECT_FALSE(container.has_value(6));
		EXPECT_FALSE(container.has_value(7));
		EXPECT_EQ(container.get_next_id(), 6);
		EXPECT_EQ(container.size(), 6);

		// ADD 6
		container.emplace_back(0);
		EXPECT_TRUE(container.has_value(5));
		EXPECT_TRUE(container.has_value(6));
		EXPECT_FALSE(container.has_value(7));
		EXPECT_EQ(container.get_next_id(), 7);
		EXPECT_EQ(container.size(), 7);

		// ADD 7
		container.emplace_back(0);
		EXPECT_TRUE(container.has_value(5));
		EXPECT_TRUE(container.has_value(6));
		EXPECT_TRUE(container.has_value(7));
		EXPECT_EQ(container.get_next_id(), 8);
		EXPECT_EQ(container.size(), 8);

		// REMOVE 5
		container.erase(5);
		EXPECT_FALSE(container.has_value(5));
		EXPECT_TRUE(container.has_value(6));
		EXPECT_TRUE(container.has_value(7));
		EXPECT_EQ(container.get_next_id(), 5);
		EXPECT_EQ(container.size(), 8);

		// REMOVE 6
		container.erase(6);
		EXPECT_FALSE(container.has_value(5));
		EXPECT_FALSE(container.has_value(6));
		EXPECT_TRUE(container.has_value(7));
		EXPECT_EQ(container.get_next_id(), 6);
		EXPECT_EQ(container.size(), 8);

		// REMOVE 7
		container.erase(7);
		EXPECT_FALSE(container.has_value(5));
		EXPECT_FALSE(container.has_value(6));
		EXPECT_FALSE(container.has_value(7));
		EXPECT_EQ(container.get_next_id(), 5);
		EXPECT_EQ(container.size(), 5);
	}

	TEST_F(stable_vector_test, try_at_returns_pointer_or_null) {
		container.insert_at(5, 500);

		int* ptr_found = container.try_at(5);
		ASSERT_NE(ptr_found, nullptr);
		EXPECT_EQ(*ptr_found, 500);

		int* ptr_empty = container.try_at(2);
		EXPECT_EQ(ptr_empty, nullptr);

		const auto& c_container = container;
		const int* c_ptr		= c_container.try_at(5);
		EXPECT_EQ(*c_ptr, 500);
	}

	TEST_F(stable_vector_test, get_returns_valid_iterator) {
		container.push_back(10); // ID 0
		container.push_back(20); // ID 1
		container.push_back(30); // ID 2

		const auto it = container.get(1);
		ASSERT_NE(it, container.end());
		EXPECT_EQ(*it, 20);
		EXPECT_EQ(container.get_id(it), 1);

		const auto& c_container = container;
		const auto cit			= c_container.get(2);
		EXPECT_EQ(*cit, 30);
	}

	TEST_F(stable_vector_test, try_get_returns_iterator_or_end) {
		container.insert_at(10, 1000);

		const auto it_found = container.try_get(10);
		EXPECT_NE(it_found, container.end());
		EXPECT_EQ(*it_found, 1000);

		const auto it_missing = container.try_get(5);
		EXPECT_EQ(it_missing, container.end());
	}

	TEST_F(stable_vector_test, const_try_get_returns_const_iterator) {
		const mstd::stable_vector<int> c_container = { 10, 20 };

		mstd::stable_vector<int> temp			   = { 1, 2, 3 };
		temp.erase(1);
		const auto& c_temp = temp;

		const auto it	   = c_temp.try_get(1);
		EXPECT_EQ(it, c_temp.cend());

		const auto it_valid = c_temp.try_get(0);
		EXPECT_EQ(*it_valid, 1);
	}

	TEST_F(stable_vector_test, slot_counting_logic) {
		EXPECT_EQ(container.active_slots(), 0);
		EXPECT_EQ(container.empty_slots(), 0);

		container.push_back(10);
		container.push_back(20);
		container.push_back(30);

		EXPECT_EQ(container.active_slots(), 3);
		EXPECT_EQ(container.empty_slots(), 0);
		EXPECT_EQ(container.size(), 3);

		container.erase(1);

		EXPECT_EQ(container.active_slots(), 2);
		EXPECT_EQ(container.empty_slots(), 1);
		EXPECT_EQ(container.size(), 3);

		container.insert_at(10, 100);
		EXPECT_EQ(container.active_slots(), 3);
		EXPECT_EQ(container.empty_slots(), 8);
		EXPECT_EQ(container.size(), 11);
	}

	TEST_F(stable_vector_test, empty_slots_after_clear) {
		container = { 1, 2, 3, 4, 5 };
		container.erase(0);
		container.erase(1);

		const size_t current_active = container.active_slots();
		const size_t current_empty	= container.empty_slots();

		EXPECT_EQ(current_active, 3);
		EXPECT_EQ(current_empty, 2);

		EXPECT_EQ(container.active_slots() + container.empty_slots(), container.size());
	}

	TEST_F(stable_vector_test, active_slots_consistency) {
		container.emplace_back(42);
		EXPECT_EQ(container.active_slots(), 1);

		container.push_back(24);
		EXPECT_EQ(container.active_slots(), 2);

		container.erase(0);
		EXPECT_EQ(container.active_slots(), 1);
	}

	// internal linkage: other test files define a different type with the same name
	namespace {
		class NonCopyableValue {
		public:
			NonCopyableValue()									 = default;
			NonCopyableValue(const NonCopyableValue&)			 = delete;
			NonCopyableValue(NonCopyableValue&&)				 = default;
			~NonCopyableValue()									 = default;

			NonCopyableValue& operator=(const NonCopyableValue&) = delete;
			NonCopyableValue& operator=(NonCopyableValue&&)		 = default;
		};
	} // namespace

	TEST_F(stable_vector_test, non_copyable_value) {
		mstd::stable_vector<NonCopyableValue> value_container;

		// INSERT ON FREE SPOT
		{
			auto test = NonCopyableValue();
			value_container.insert(NonCopyableValue());
			// value_container.insert(test);						// is not copyable
			value_container.insert(std::move(test));

			// value_container.insert(NonCopyableValue(), 2);	// is not copyable
			// value_container.insert(test, 2);					// is not copyable
			// value_container.insert(std::move(test), 2);		// is not copyable

			// value_container.insert({ NonCopyableValue() });	// is not copyable
			// value_container.insert({ test });					// is not copyable
			// value_container.insert({ std::move(test) });		// is not copyable

			ASSERT_TRUE(true);
		}

		// INSERT AT IDX
		{
			auto test = NonCopyableValue();
			value_container.insert_at(0, NonCopyableValue());
			// value_container.insert_at(1, test);						// is not copyable
			value_container.insert_at(2, std::move(test));

			// value_container.insert_at(3, NonCopyableValue(), 2);		// is not copyable
			// value_container.insert_at(4, test, 2);					// is not copyable
			// value_container.insert_at(5, std::move(test), 2);			// is not copyable

			// value_container.insert_at(6, { NonCopyableValue() });		// is not copyable
			// value_container.insert_at(7, { test });					// is not copyable
			// value_container.insert_at(8, { std::move(test) });		// is not copyable

			ASSERT_TRUE(true);
		}

		// EMPLACE ON FREE SPOT
		{
			value_container.emplace();

			ASSERT_TRUE(true);
		}

		// EMPLACE AT IDX
		{
			value_container.emplace_at(0);

			ASSERT_TRUE(true);
		}

		// EMPLACE BACK
		{
			value_container.emplace_back();

			ASSERT_TRUE(true);
		}

		// PUSH BACK
		{
			auto test = NonCopyableValue();
			value_container.push_back(NonCopyableValue());
			// value_container.push_back(test);					// is not copyable
			value_container.push_back(std::move(test));

			ASSERT_TRUE(true);
		}
	}

	// internal linkage: other test files define a different type with the same name
	namespace {
		class NonMovableValue {
		public:
			NonMovableValue()								   = default;
			NonMovableValue(const NonMovableValue&)			   = default;
			NonMovableValue(NonMovableValue&&)				   = delete;
			~NonMovableValue()								   = default;

			NonMovableValue& operator=(const NonMovableValue&) = default;
			NonMovableValue& operator=(NonMovableValue&&)	   = delete;
		};
	} // namespace

	TEST_F(stable_vector_test, non_movable_value) {
		mstd::stable_vector<NonMovableValue> value_container;

		// INSERT ON FREE SPOT
		{
			// auto test = NonMovableValue();
			// value_container.insert(NonMovableValue());			// is not movable
			// value_container.insert(test);							// is not movable
			// value_container.insert(std::move(test));				// is not movable

			// value_container.insert(NonMovableValue(), 2);			// is not movable
			// value_container.insert(test, 2);						// is not movable
			// value_container.insert(std::move(test), 2);			// is not movable

			// value_container.insert({ NonMovableValue() });		// is not movable
			// value_container.insert({ test });						// is not movable
			// value_container.insert({ std::move(test) });			// is not movable

			ASSERT_TRUE(true);
		}

		// INSERT AT IDX
		{
			// auto test = NonMovableValue();
			// value_container.insert_at(0, NonMovableValue());			// is not movable
			// value_container.insert_at(1, test);						// is not movable
			// value_container.insert_at(2, std::move(test));			// is not movable

			// value_container.insert_at(3, NonMovableValue(), 2);		// is not movable
			// value_container.insert_at(4, test, 2);					// is not movable
			// value_container.insert_at(5, std::move(test), 2);			// is not movable

			// value_container.insert_at(6, { NonMovableValue() });		// is not movable
			// value_container.insert_at(7, { test });					// is not movable
			// value_container.insert_at(8, { std::move(test) });		// is not movable

			ASSERT_TRUE(true);
		}

		// EMPLACE ON FREE SPOT
		{
			// value_container.emplace(); // is not movable

			ASSERT_TRUE(true);
		}

		// EMPLACE AT IDX
		{
			// value_container.emplace_at(0); // is not movable

			ASSERT_TRUE(true);
		}

		// EMPLACE BACK
		{
			// value_container.emplace_back(); // is not movable

			ASSERT_TRUE(true);
		}

		// PUSH BACK
		{
			// auto test = NonMovableValue();
			// value_container.push_back(NonMovableValue());	// is not movable
			// value_container.push_back(test);				// is not movable
			// value_container.push_back(std::move(test));	// is not movable

			ASSERT_TRUE(true);
		}
	}

	TEST_F(stable_vector_test, copy_constructor_and_assignment) {
		container = { 10, 20, 30 };
		container.erase(1);

		const mstd::stable_vector<int> copy_constructed(container);
		EXPECT_EQ(copy_constructed.size(), 3);
		EXPECT_EQ(copy_constructed.active_slots(), 2);
		EXPECT_TRUE(copy_constructed.has_value(0));
		EXPECT_FALSE(copy_constructed.has_value(1));
		EXPECT_TRUE(copy_constructed.has_value(2));

		mstd::stable_vector<int> copy_assigned;
		copy_assigned = container;
		EXPECT_EQ(copy_assigned.active_slots(), 2);
		EXPECT_EQ(copy_assigned.at(2), 30);
	}

	TEST_F(stable_vector_test, move_constructor_and_assignment) {
		mstd::stable_vector<int> original = { 1, 2, 3 };

		mstd::stable_vector<int> move_constructed(std::move(original));
		EXPECT_EQ(move_constructed.active_slots(), 3);
		EXPECT_EQ(move_constructed.at(1), 2);
		EXPECT_TRUE(original.empty());

		mstd::stable_vector<int> move_assigned;
		move_assigned = std::move(move_constructed);
		EXPECT_EQ(move_assigned.active_slots(), 3);
		EXPECT_EQ(move_assigned.at(2), 3);
	}

	TEST_F(stable_vector_test, erase_iterator_range) {
		container		 = { 10, 20, 30, 40, 50 }; // ID: 0, 1, 2, 3, 4

		const auto first = std::next(container.begin(), 1); // 20
		const auto last	 = std::next(container.begin(), 3); // 40

		container.erase(first, last);

		EXPECT_EQ(container.active_slots(), 3);
		EXPECT_TRUE(container.has_value(0));
		EXPECT_FALSE(container.has_value(1)); // 20 deleted
		EXPECT_FALSE(container.has_value(2)); // 30 deleted
		EXPECT_TRUE(container.has_value(3));
		EXPECT_TRUE(container.has_value(4));

		EXPECT_EQ(container.at(0), 10);
		EXPECT_EQ(container.at(3), 40);
		EXPECT_EQ(container.at(4), 50);
	}

	TEST_F(stable_vector_test, deep_free_list_recycling) {
		container = { 0, 10, 20, 30, 40 }; // IDs: 0, 1, 2, 3, 4

		container.erase(1);
		container.erase(3);

		EXPECT_EQ(container.active_slots(), 3);
		EXPECT_FALSE(container.has_value(1));
		EXPECT_FALSE(container.has_value(3));

		container.push_back(99);
		container.push_back(88);

		EXPECT_EQ(container.active_slots(), 5);
		EXPECT_TRUE(container.has_value(1));
		EXPECT_TRUE(container.has_value(3));

		EXPECT_EQ(container.at(3), 99);
		EXPECT_EQ(container.at(1), 88);
	}

	TEST_F(stable_vector_test, clear_removes_all_elements) {
		container = { 1, 2, 3 };
		container.clear();

		EXPECT_TRUE(container.empty());
		EXPECT_EQ(container.active_slots(), 0);
		EXPECT_EQ(container.size(), 0); // clear()
	}

	TEST_F(stable_vector_test, swap_exchanges_contents) {
		mstd::stable_vector<int> v1 = { 1, 2 };
		mstd::stable_vector<int> v2 = { 9, 8, 7 };

		v1.swap(v2);

		EXPECT_EQ(v1.active_slots(), 3);
		EXPECT_EQ(v1.at(0), 9);

		EXPECT_EQ(v2.active_slots(), 2);
		EXPECT_EQ(v2.at(0), 1);
	}

	TEST_F(stable_vector_test, reverse_iteration) {
		container = { 10, 20, 30 };

		auto it	  = container.rbegin();
		EXPECT_EQ(*it, 30);
		++it;
		EXPECT_EQ(*it, 20);
		++it;
		EXPECT_EQ(*it, 10);
		++it;
		EXPECT_EQ(it, container.rend());
	}

	TEST_F(stable_vector_test, iterator_range_constructor) {
		std::vector<int> src = { 5, 10, 15 };
		mstd::stable_vector<int> c(src.begin(), src.end());

		EXPECT_EQ(c.size(), 3);
		EXPECT_EQ(c.at(0), 5);
		EXPECT_EQ(c.at(2), 15);
	}

	TEST_F(stable_vector_test, insert_iterator_range) {
		container.push_back(1);
		std::vector<int> to_insert = { 2, 3 };

		container.insert(to_insert.begin(), to_insert.end());

		EXPECT_EQ(container.active_slots(), 3);
		EXPECT_EQ(container.at(0), 1);
		EXPECT_EQ(container.at(1), 2);
		EXPECT_EQ(container.at(2), 3);
	}

	TEST_F(stable_vector_test, relational_operators) {
		mstd::stable_vector<int> c1 = { 1, 2, 3 };
		mstd::stable_vector<int> c2 = { 1, 2, 4 };
		mstd::stable_vector<int> c3 = { 1, 2, 3, 4 };

		EXPECT_TRUE(c1 < c2); // 3 < 4
		EXPECT_TRUE(c1 <= c2);
		EXPECT_TRUE(c2 > c1);
		EXPECT_TRUE(c2 >= c1);
		EXPECT_TRUE(c1 < c3); // c1 is shorter
	}

	TEST_F(stable_vector_test, resize_shrinks_and_fills_holes) {
		container = { 1, 2, 3, 4, 5 };
		container.erase(1);
		container.erase(3);
		EXPECT_EQ(container.size(), 5);
		EXPECT_EQ(container.empty_slots(), 2);

		container.resize(3); // erases ids >= 3, fills hole at id 1
		EXPECT_EQ(container.size(), 3);
		EXPECT_EQ(container.empty_slots(), 0);
		EXPECT_EQ(container[0], 1);
		EXPECT_EQ(container[1], 0);
		EXPECT_EQ(container[2], 3);

		container.resize(5, 7);
		EXPECT_EQ(container.size(), 5);
		EXPECT_EQ(container[4], 7);

		container.resize(0);
		EXPECT_TRUE(container.empty());
		EXPECT_EQ(container.size(), 0);
	}

	TEST_F(stable_vector_test, insert_count_reuses_free_slots) {
		container = { 1, 2, 3, 4 };
		container.erase(0);
		container.erase(1);
		container.erase(2);
		EXPECT_EQ(container.empty_slots(), 3);

		container.insert(9, 2); // less values than free slots
		EXPECT_EQ(container.size(), 4);
		EXPECT_EQ(container.active_slots(), 3);
		EXPECT_EQ(container.empty_slots(), 1);

		const std::vector<int> values { 5, 6, 7 };
		container.insert(values.begin(), values.end()); // more values than free slots
		EXPECT_EQ(container.size(), 6);
		EXPECT_EQ(container.empty_slots(), 0);
	}

	TEST_F(stable_vector_test, insert_at_iterator_with_count) {
		container = { 1, 2, 3 };
		container.insert_at(container.cbegin(), 8, 2);
		EXPECT_EQ(container[0], 8);
		EXPECT_EQ(container[1], 8);
		EXPECT_EQ(container[2], 3);
	}

	// regression: insert_at on a free id when other ids are already moved corrupted the id table
	TEST(stable_vector_regression, insert_at_free_ids_and_erase) {
		stable_vector<int> vector;
		vector.insert_at(10, 1);
		vector.insert_at(0, 2);
		vector.insert_at(5, 3);
		vector.erase(0);
		ASSERT_EQ(vector.size(), 11);
		EXPECT_TRUE(vector.has_value(10) && vector.has_value(5) && !vector.has_value(0));
		EXPECT_EQ(vector.at(10), 1);
		EXPECT_EQ(vector.at(5), 3);
		vector.erase(10);
		EXPECT_EQ(vector.size(), 6); // free ids at the end are removed
		EXPECT_EQ(vector.at(5), 3);
		EXPECT_EQ(vector.get_id(vector.begin()), 5);
	}

	TEST(stable_vector_comparison, same_values_with_other_ids) {
		// the same values in storage, but the ids differ: 1 was erased and the last value moved to its place
		stable_vector<int> moved = { 1, 2, 3 };
		moved.erase(1);
		stable_vector<int> plain = { 1, 3, 9 };
		plain.erase(2);
		EXPECT_TRUE(std::equal(moved.begin(), moved.end(), plain.begin(), plain.end()));
		EXPECT_FALSE(moved == plain);
		EXPECT_TRUE(moved != plain);
		EXPECT_NE(moved < plain, plain < moved);
		EXPECT_TRUE(plain == plain);
		EXPECT_FALSE(plain < plain);

		stable_vector<int> bigger = { 1, 4 };
		EXPECT_TRUE(plain < bigger);
		EXPECT_FALSE(bigger < plain);
		EXPECT_FALSE(plain == bigger);
	}

	TEST(stable_vector_regression, insert_at_replaces_and_fills) {
		stable_vector<int> values = { 1, 2, 3 };
		EXPECT_EQ(*values.insert_at(1, 20), 20); // replaces
		EXPECT_EQ(values.size(), 3u);
		EXPECT_EQ(*values.insert_at(3, 4), 4); // the next id
		EXPECT_EQ(*values.insert_at(6, 7), 7); // ids 4 and 5 stay free
		EXPECT_EQ(values.size(), 7u);
		EXPECT_EQ(values.empty_slots(), 2u);
		EXPECT_FALSE(values.has_value(5));
		EXPECT_EQ(values[1], 20);
		EXPECT_EQ(values[6], 7);
	}

	TEST(stable_vector_regression, resize_with_free_ids) {
		stable_vector<int> values = { 1, 2, 3, 4 };
		values.erase(2);
		values.resize(2); // id 3 has a value, id 2 is free
		EXPECT_EQ(values.size(), 2u);
		values.resize(2); // no change
		EXPECT_EQ(values.size(), 2u);
		values.resize(4);
		EXPECT_EQ(values.active_slots(), 4u);
		EXPECT_EQ(values[3], 0);
	}

	TEST(stable_vector_regression, free_id_in_const_access) {
		stable_vector<int> values = { 1, 2, 3 };
		values.erase(1);
		const stable_vector<int>& constant = values;
		EXPECT_EQ(constant.try_at(1), nullptr);
		EXPECT_EQ(*constant.try_at(2), 3);
		EXPECT_EQ(constant.try_get(1), constant.cend());
		EXPECT_EQ(*constant.try_get(2), 3);
		EXPECT_EQ(values.erase(1), values.end()); // already free
		EXPECT_EQ(values.active_slots(), 2u);
	}

	// equal vectors give the same ids to the next values
	TEST(stable_vector_regression, comparison_of_free_ids) {
		stable_vector<int> a = { 1, 2, 3 }, b = a;
		a.erase(0);
		a.erase(1);
		b.erase(1);
		b.erase(0);
		EXPECT_EQ(a[2], b[2]);
		EXPECT_EQ(a.get_next_id(), 1u);
		EXPECT_EQ(b.get_next_id(), 0u);
		EXPECT_FALSE(a == b);
	}

	// std::vector<bool> has no bool&, the containers work with bool like with other types
	TEST(stable_vector_bool, references_pointers_and_iterators) {
		stable_vector<bool> values = { true, false, true };
		static_assert(std::is_same_v<decltype(values[0]), bool&>);
		static_assert(std::is_same_v<decltype(std::as_const(values)[0]), const bool&>);
		static_assert(std::is_same_v<decltype(*values.begin()), bool&>);
		static_assert(std::is_convertible_v<stable_vector<bool>::iterator, stable_vector<bool>::const_iterator>);
		static_assert(!std::is_convertible_v<stable_vector<bool>::const_iterator, stable_vector<bool>::iterator>);
#if _MSTD_HAS_CXX20
		static_assert(std::contiguous_iterator<stable_vector<bool>::iterator>);
		static_assert(std::contiguous_iterator<stable_vector<bool>::const_iterator>);
		stable_vector<bool> empty;
		EXPECT_EQ(std::to_address(empty.begin()), empty.data());
		EXPECT_EQ(std::to_address(values.end()), values.data() + 3);
#endif
		bool& reference = values[1];
		reference		= true;
		EXPECT_TRUE(std::as_const(values)[1]);
		EXPECT_EQ(values.data() + 1, &reference);
		*values.try_at(1) = false;
		values.data()[0]  = false;
		*values.begin()	  = !values.front();
		EXPECT_TRUE(values == (stable_vector<bool> { true, false, true }));
			for (bool& value : values) { value = !value; }
		EXPECT_TRUE(values == (stable_vector<bool> { false, true, false }));
		std::sort(values.begin(), values.end());
		EXPECT_TRUE(values.back());
		EXPECT_FALSE(*std::next(values.crbegin()));
		EXPECT_EQ(values.cend() - values.begin(), 3);
	}

	TEST(stable_vector_bool, is_like_vector_of_other_type) {
		stable_vector<bool> bools;
		stable_vector<int> ints;
		std::mt19937 random(1); // NOLINT(bugprone-random-generator-seed,cert-msc51-cpp): the same values in every run
		const auto check = [&] {
			ASSERT_EQ(bools.size(), ints.size());
			ASSERT_TRUE(std::equal(bools.begin(), bools.end(), ints.begin(), ints.end(),
			  [](const bool& a, const int b) { return a == (b != 0); }));
				for (size_t id = 0; id != ints.size(); ++id) {
					ASSERT_EQ(bools.has_value(id), ints.has_value(id));
						if (ints.has_value(id)) { ASSERT_EQ(bools[id], ints[id] != 0); }
				}
		};
			for (int i = 0; i != 5000; ++i) {
				const size_t id	  = random() % 12;
				const bool value  = random() % 2 != 0;
				const auto copies = random() % 4;
				const std::vector<bool> range(copies, value);
				const std::vector<int> int_range(copies, value ? 1 : 0);
					switch (random() % 8) {
					case 0:
						bools.push_back(value);
						ints.push_back(value ? 1 : 0);
						break;
					case 1:
						bools.insert_at(id, value);
						ints.insert_at(id, value ? 1 : 0);
						break;
					case 2:
							if (id < ints.size()) {
								bools.erase(id);
								ints.erase(id);
							}
						break;
					case 3:
						bools.resize(id, value);
						ints.resize(id, value ? 1 : 0);
						break;
					case 4:
						bools.insert(range.begin(), range.end());
						ints.insert(int_range.begin(), int_range.end());
						break;
					case 5:
						bools.insert_at(id, value, copies);
						ints.insert_at(id, value ? 1 : 0, copies);
						break;
					case 6:
							if (!ints.empty()) {
								const auto pos = static_cast<std::ptrdiff_t>(id % ints.active_slots());
								bools.erase(bools.begin() + pos);
								ints.erase(ints.begin() + pos);
							}
						break;
						default: {
							stable_vector<bool> copy(bools);
							EXPECT_EQ(copy, bools);
							bools = std::move(copy);
							break;
						}
					}
				check();
			}
	}

#if _MSTD_HAS_CXX20 && defined(__cpp_lib_constexpr_vector)
	TEST(stable_vector_bool, constexpr_in_cxx20) {
		static_assert([] {
			stable_vector<bool> values = { true, false, true };
			values.erase(0);
			values.push_back(true);
			values[1] = true;
			return values[0] && values[1] && values[2] && values.size() == 3;
		}());
	}
#endif

// a failed assert stops the program in debug builds outside Windows
#if !_MSTD_DEBUG_BUILD || defined(_WIN32)
	TEST(stable_vector_regression, id_out_of_range) {
		stable_vector<int> values = { 1, 2 };
		EXPECT_EQ(values.erase(5), values.end());
		EXPECT_EQ(values.size(), 2u);
	}

	TEST(stable_vector_regression, asserts_of_a_free_id) {
		stable_vector<int> values = { 1, 2, 3 };
		values.erase(1);
		const stable_vector<int>& constant = values;
		// the free id points right after the values and end() is the position of the first free id
		EXPECT_EQ(values.get(1), values.end());
		EXPECT_EQ(constant.get(1), constant.cend());
		EXPECT_EQ(values.get_id(values.end()), 1u);
		EXPECT_EQ(constant.get_id(constant.cend()), 1u);
		EXPECT_EQ(*constant.get(2), 3);
		EXPECT_EQ(constant.get_id(constant.cbegin()), 0u);
	}
#endif

	TEST(stable_vector_regression, push_back_doubles_the_capacity) {
		stable_vector<int> values;
		size_t reallocations = 0;
			for (int i = 0; i != 10'000; ++i) {
				const size_t capacity = values.capacity();
				values.push_back(i);
				reallocations += values.capacity() != capacity ? 1u : 0u;
			}
		EXPECT_LE(reallocations, 20u); // it was 10000: every push_back() copied the ids
		EXPECT_EQ(values[9999], 9999);
	}

	TEST(stable_vector_regression, erase_returns_the_value_moved_into_the_gap) {
		stable_vector<int> values = { 1, 2, 3, 4, 5, 6 };
			for (auto it = values.begin(); it != values.end();) {
					if (*it % 2 == 0) { it = values.erase(it); }
					else { ++it; }
			}
		EXPECT_EQ(values.active_slots(), 3u);
			for (const int value : values) { EXPECT_EQ(value % 2, 1); }

		values = { 1, 2, 3, 4 };
		EXPECT_EQ(*values.erase(1), 4);
		EXPECT_EQ(*values.erase(3), 3);
		auto it = values.erase(2);
		EXPECT_EQ(it, values.end());
		it = values.erase(values.cbegin());
		EXPECT_EQ(it, values.end());
		EXPECT_TRUE(values.empty());
	}

	TEST(stable_vector_regression, erase_of_a_range_returns_its_position) {
		stable_vector<int> values = { 0, 1, 2, 3, 4, 5, 6 };
		auto it					  = values.erase(values.begin() + 1, values.begin() + 3);
		EXPECT_EQ(std::distance(values.begin(), it), 1);
		EXPECT_EQ(values.active_slots(), 5u);
			for (const size_t id : { 0u, 3u, 4u, 5u, 6u }) { EXPECT_EQ(values[id], static_cast<int>(id)); }
			for (const size_t id : { 1u, 2u }) { EXPECT_FALSE(values.has_value(id)); }

		// the rest of the values, also the ones which were moved into the range
		it = values.erase(values.cbegin() + 1, values.cend());
		EXPECT_EQ(it, values.end());
		EXPECT_EQ(values.active_slots(), 1u);
		EXPECT_EQ(values.size(), 1u);
		values = { 0, 1, 2, 3 };
		values.erase(1, 1);	  // nothing
		values.erase(1, 100); // ids
		EXPECT_EQ(values.size(), 1u);
	}

	TEST(stable_vector_regression, comparison_of_floating_points) {
		const stable_vector<double> a = { 1., 2. }, b = { 1., 3. }, nan = { 1., std::numeric_limits<double>::quiet_NaN() };
		EXPECT_TRUE(a < b);
		EXPECT_TRUE(b >= a);
		EXPECT_FALSE(a < a);
		EXPECT_FALSE(a < nan);
#if _MSTD_HAS_CXX20
		static_assert(std::is_same_v<decltype(a <=> b), std::partial_ordering>);
		static_assert(std::is_same_v<decltype(stable_vector<int>() <=> stable_vector<int>()), std::strong_ordering>);
#endif
	}

	TEST(stable_vector_regression, value_of_the_same_vector) {
		const std::string text(40, 'a');
		stable_vector<std::string> values = { text, "b" };
		values.insert_at(5, values[0], 4);
			for (const size_t id : { 5u, 6u, 7u, 8u }) { EXPECT_EQ(values[id], text); }
		values = { text, "b" };
		values.insert(values[0], 10);
		EXPECT_EQ(values[11], text);

		values = { "a", text, "c" };
		values.erase(0);
		values.resize(2, values[1]);
		EXPECT_EQ(values[0], text);
		EXPECT_EQ(values[1], text);
	}

	TEST(stable_vector_regression, try_functions_with_id_out_of_range) {
		stable_vector<int> values		   = { 1, 2 };
		const stable_vector<int>& constant = values;
		EXPECT_EQ(values.try_at(5), nullptr);
		EXPECT_EQ(constant.try_at(5), nullptr);
		EXPECT_EQ(values.try_get(5), values.end());
		EXPECT_EQ(constant.try_get(5), constant.cend());
	}

	TEST(stable_vector_regression, insert_of_a_range_which_is_read_once) {
		std::istringstream stream("1 2 3");
		stable_vector<int> values = { 0 };
		const auto it			  = values.insert(std::istream_iterator<int>(stream), std::istream_iterator<int>());
		EXPECT_EQ(*it, 1);
		EXPECT_EQ(values.size(), 4u);
		EXPECT_EQ(values.active_slots(), 4u);
			for (size_t id = 0; id != 4; ++id) { EXPECT_EQ(values.at(id), static_cast<int>(id)); }
	}

	TEST(stable_vector_regression, value_moved_to_itself) {
		stable_vector<std::vector<int>> values;
		values.push_back({ 1, 2, 3 });
		values.insert_at(0, std::move(values[0]));
		EXPECT_EQ(values[0].size(), 3u);
	}

	TEST(stable_vector_regression, insert_at_end) {
		stable_vector<int> values = { 1, 2 };
		EXPECT_EQ(*values.insert_at(values.cend(), 3), 3); // it read an id outside of the table
		EXPECT_EQ(values.at(2), 3);
		values.erase(0);
		values.insert_at(values.cend(), 4); // the free id
		EXPECT_EQ(values.at(0), 4);
		values.insert_at(values.cend(), 5, 2);
		values.insert_at(values.cend(), { 6, 7 });
		EXPECT_EQ(values.at(4), 5);
		EXPECT_EQ(values.at(6), 7);
		EXPECT_EQ(values.size(), 7u);
	}
} // namespace mstd::test
