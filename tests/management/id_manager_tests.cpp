#include <gtest/gtest.h>
#include <mstd/id_manager.hpp>
#include <pch.hpp>

namespace mstd::test {
	class id_manager_test : public ::testing::Test {
	protected:
		id32_manager manager;
	};

	TEST_F(id_manager_test, smallest_id_first_reuse) {
		std::ignore = manager.get_next_id(); // 0
		std::ignore = manager.get_next_id(); // 1
		std::ignore = manager.get_next_id(); // 2
		std::ignore = manager.get_next_id(); // 3

		manager.return_id(2);
		manager.return_id(0);
		manager.return_id(1);

		EXPECT_EQ(manager.get_next_id(), 0);
		EXPECT_EQ(manager.get_next_id(), 1);
		EXPECT_EQ(manager.get_next_id(), 2);
		EXPECT_EQ(manager.get_next_id(), 4);
	}

	TEST_F(id_manager_test, complex_update_removed_ids) {
			for (int i = 0; i < 5; ++i) { std::ignore = manager.get_next_id(); }

		manager.return_id(1);
		manager.return_id(3);

		manager.return_id(4);

		EXPECT_EQ(manager.get_next_id(), 1);
		EXPECT_EQ(manager.get_next_id(), 3);
		EXPECT_EQ(manager.get_next_id(), 4);
	}

	TEST_F(id_manager_test, boundary_returns) {
		std::ignore = manager.get_next_id(); // 0

		EXPECT_FALSE(manager.return_id(1));

		EXPECT_FALSE(manager.return_id(100));
	}

	TEST_F(id_manager_test, copy_and_move) {
		// a copy allocates, so it can throw
		static_assert(!std::is_nothrow_copy_constructible_v<id32_manager> && !std::is_nothrow_copy_assignable_v<id32_manager>);
		static_assert(std::is_nothrow_move_constructible_v<id32_manager> && std::is_nothrow_move_assignable_v<id32_manager>);
			for (int i = 0; i < 3; ++i) { std::ignore = manager.get_next_id(); }
		manager.return_id(1);

		id32_manager copy(manager);
		EXPECT_EQ(copy.get_next_id(), 1);
		EXPECT_EQ(copy.get_next_id(), 3);
		EXPECT_EQ(manager.get_next_id(), 1);

		const id32_manager moved(std::move(copy));
		manager = moved;
		EXPECT_EQ(manager.get_next_id(), 4);
	}

	TEST(id_manager_static, bad_id_definition) {
		EXPECT_EQ(id8_manager::bad_id(), 255);
		EXPECT_EQ(id16_manager::bad_id(), 65535);
	}

	TEST_F(id_manager_test, reset_and_persistence) {
			for (int i = 0; i < 10; ++i) { std::ignore = manager.get_next_id(); }
		manager.return_id(5);

		manager.reset();

		EXPECT_EQ(manager.get_next_id(), 0);
		EXPECT_EQ(manager.get_next_id(), 1);
	}

	TEST(id_manager_static, small_id_type_limits) {
		mstd::id8_manager manager;
		static_assert(mstd::id8_manager::bad_id() == 255);
			for (int i = 0; i != 255; ++i) { EXPECT_EQ(manager.get_next_id(), i); }
		EXPECT_EQ(manager.get_next_id(), mstd::id8_manager::bad_id());
		EXPECT_FALSE(manager.return_id(mstd::id8_manager::bad_id()));
		EXPECT_TRUE(manager.return_id(7));
		EXPECT_EQ(manager.get_next_id(), 7);
	}

	TEST(id_manager_static, returned_ids_and_errors) {
		id8_manager manager;
		EXPECT_FALSE(manager.return_id(0)); // never used
		EXPECT_EQ(manager.get_next_id(), 0);
		EXPECT_EQ(manager.get_next_id(), 1);
		EXPECT_TRUE(manager.return_id(0));
		EXPECT_FALSE(manager.return_id(0)); // returned twice
		EXPECT_FALSE(manager.return_id(id8_manager::bad_id()));
		EXPECT_TRUE(manager.return_id(1)); // every id is free
		EXPECT_FALSE(manager.return_id(1));
		EXPECT_EQ(manager.get_next_id(), 0);
	}
} // namespace mstd::test
