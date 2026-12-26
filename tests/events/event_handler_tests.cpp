#include <gtest/gtest.h>
#include <functional>
#include <memory>
#include <mstd/event_handler.hpp>
#include <pch.hpp>
#include <type_traits>
#include <utility>
#include <vector>

namespace mstd::test {
	TEST(event_handler, basic_invoke) {
		mstd::method_event_handler handler;
		int call_count = 0;

		handler += [&] { call_count++; };
		handler += [&] { call_count++; };

		handler.invoke();
		EXPECT_EQ(call_count, 2);
	}

	TEST(event_handler, argument_passing) {
		mstd::event_handler<int, std::string> handler;
		int received_int = 0;
		std::string received_str;

		handler.add_callback([&](const int i, const std::string& s) {
			received_int = i;
			received_str = s;
		});

		handler(10, "Test");
		EXPECT_EQ(received_int, 10);
		EXPECT_EQ(received_str, "Test");
	}

	TEST(event_handler, reentrancy_safety_self_removal) {
		mstd::method_event_handler handler;
		mstd::event_id id1;
		bool second_called	 = false;
		int first_call_count = 0;

		id1					 = handler.add_callback([&] {
			first_call_count++;
			handler.remove_callback(id1);
		});

		handler.add_callback([&] { second_called = true; });

		EXPECT_NO_THROW(handler.invoke());
		EXPECT_EQ(first_call_count, 1);
		EXPECT_TRUE(second_called);

		EXPECT_FALSE(handler.remove_callback(id1));
	}

	TEST(event_handler, ordered_map_execution_order) {
		mstd::event_handler<std::vector<int>&> handler;

		handler += [](std::vector<int>& v) { v.push_back(1); };
		handler += [](std::vector<int>& v) { v.push_back(2); };
		handler += [](std::vector<int>& v) { v.push_back(3); };

		std::vector<int> results;
		handler.invoke(results);

		const std::vector<int> expected = { 1, 2, 3 };
		EXPECT_EQ(results, expected);
	}

	TEST(event_handler, remove_and_clear) {
		mstd::method_event_handler handler;
		const auto id = handler += [] {};

		EXPECT_TRUE(handler.remove_callback(id));

		handler += [] {};
		handler += [] {};
		handler.remove_all_callbacks();

		int counter = 0;
		handler += [&] { counter++; };
		handler.remove_all_callbacks();
		handler();
		EXPECT_EQ(counter, 0);
	}

	TEST(event_handler, every_callback_gets_own_arguments) {
		mstd::event_handler<std::string> handler;
		std::vector<std::string> received;

			for (size_t i = 0; i != 3; ++i) {
				handler += [&received](std::string&& value) { received.push_back(std::move(value)); };
			}

		handler(std::string("event"));
		ASSERT_EQ(received.size(), 3);
			for (const auto& value : received) { EXPECT_EQ(value, "event"); }
	}

	TEST(event_handler, invoke_with_lvalues) {
		mstd::event_handler<int, std::string> handler;
		int sum = 0;
		std::string last;
		handler += [&sum](int value, const std::string& text) { sum += value + static_cast<int>(text.size()); };
		handler += [&last](int, std::string text) { last = std::move(text); };

		const int value		   = 2;
		const std::string text = "abc";
		handler.invoke(value, text);
		handler(value, text);
		EXPECT_EQ(sum, 10);
		EXPECT_EQ(last, "abc");
		EXPECT_EQ(text, "abc");
	}

	TEST(event_handler, rvalue_reference_arguments) {
		mstd::event_handler<std::string&&> handler;
		std::vector<std::string> received;

			for (size_t i = 0; i != 3; ++i) {
				handler += [&received](std::string&& value) { received.push_back(std::move(value)); };
			}

		handler(std::string("event"));
		ASSERT_EQ(received.size(), 3);
			for (const auto& value : received) { EXPECT_EQ(value, "event"); }
	}

	// counts its copies
	class counting_callback {
	public:
		explicit counting_callback(int& copies) noexcept : _copies(&copies) {}

		counting_callback(const counting_callback& other) noexcept : _copies(other._copies) { ++*_copies; }

		counting_callback(counting_callback&&) noexcept			   = default;
		counting_callback& operator=(const counting_callback&)	   = delete;
		counting_callback& operator=(counting_callback&&) noexcept = delete;
		~counting_callback()									   = default;

		void operator()() const {}

	private:
		int* _copies;
	};

	TEST(event_handler, invoke_does_not_copy_callbacks) {
		mstd::method_event_handler handler;
		int copies = 0;
		handler += counting_callback(copies);
		handler += counting_callback(copies);

		copies = 0;
		handler();
		handler();
		EXPECT_EQ(copies, 0);
	}

	TEST(event_handler, callback_keeps_its_state) {
		mstd::event_handler<int&> handler;
		handler += [calls = 0](int& result) mutable { result = ++calls; };

		int result = 0;
		handler(result);
		handler(result);
		EXPECT_EQ(result, 2);
	}

	TEST(event_handler, move_takes_the_callbacks) {
		static_assert(std::is_nothrow_move_constructible_v<mstd::method_event_handler>);
		static_assert(std::is_nothrow_move_assignable_v<mstd::method_event_handler>);
		mstd::method_event_handler handler;
		int copies = 0;
		int calls  = 0;
		handler += counting_callback(copies);
		const auto id = handler += [&calls] { ++calls; };

		copies		  = 0;
		mstd::method_event_handler moved(std::move(handler));
		EXPECT_EQ(copies, 0);
		handler(); // NOLINT(bugprone-use-after-move,clang-analyzer-cplusplus.Move): no callbacks after a move
		EXPECT_EQ(calls, 0);
		moved();
		EXPECT_EQ(calls, 1);

		handler = std::move(moved);
		EXPECT_EQ(copies, 0);
		EXPECT_TRUE(handler.remove_callback(id));
		handler();
		EXPECT_EQ(calls, 1);
	}

	TEST(event_handler, copy_has_its_own_callbacks) {
		mstd::event_handler<int&> handler;
		const auto id = handler += [calls = 0](int& result) mutable { result = ++calls; };

		mstd::event_handler<int&> copy(handler);
		int result = 0;
		handler(result);
		handler(result);
		copy(result);
		EXPECT_EQ(result, 1);

		EXPECT_TRUE(copy.remove_callback(id));
		handler(result);
		EXPECT_EQ(result, 3);

		copy = handler;
		copy(result);
		EXPECT_EQ(result, 4);
		const auto& same = copy;
		copy			 = same;
		copy(result);
		EXPECT_EQ(result, 5);
		copy = mstd::event_handler<int&>();
		copy(result);
		EXPECT_EQ(result, 5);
	}

	TEST(event_handler, changes_from_a_callback) {
		mstd::method_event_handler handler;
		int added = 0;
		int last  = 0;
		handler += [&] { handler += [&added] { ++added; }; };
		handler += [&last] { ++last; };

		// a callback added in an invocation is called by the next one
		handler();
		EXPECT_EQ(added, 0);
		handler();
		EXPECT_EQ(added, 1);
		EXPECT_EQ(last, 2);

		// every callback registered at the start is called
		handler.remove_all_callbacks();
		handler += [&handler] { handler.remove_all_callbacks(); };
		handler += [&last] { ++last; };
		handler();
		EXPECT_EQ(last, 3);
		handler();
		EXPECT_EQ(last, 3);
	}

	TEST(event_handler, handler_destroyed_by_a_callback) {
		auto handler = std::make_unique<mstd::method_event_handler>();
		int calls	 = 0;
		*handler += [&handler, &calls] {
			handler.reset();
			++calls;
		};
		*handler += [&calls] { ++calls; };
		(*handler)();
		EXPECT_EQ(handler, nullptr);
		EXPECT_EQ(calls, 2);
	}

	TEST(event_handler, id_is_not_reused) {
		mstd::method_event_handler handler;
		int calls		 = 0;
		const auto first = handler += [] {};
		EXPECT_TRUE(handler.remove_callback(first));
		const auto second = handler += [&calls] { ++calls; };

		// the same place, another callback
		EXPECT_EQ(first.id, second.id);
		EXPECT_NE(first, second);
		EXPECT_FALSE(handler.remove_callback(first));
		EXPECT_FALSE(handler -= first);
		handler();
		EXPECT_EQ(calls, 1);
		EXPECT_TRUE(handler -= second);
		EXPECT_FALSE(handler -= second);

		// also after removing every callback and after an assignment
		const auto third = handler += [] {};
		handler.remove_all_callbacks();
		handler += [&calls] { ++calls; };
		EXPECT_FALSE(handler.remove_callback(third));
		const auto fourth = handler += [] {};
		handler			  = mstd::method_event_handler();
		handler += [] {};
		handler += [&calls] { ++calls; };
		EXPECT_FALSE(handler.remove_callback(fourth));
		handler();
		EXPECT_EQ(calls, 2);
	}

	TEST(event_handler, id_after_an_assignment) {
		// callbacks added after an assignment have other ids than the ones from before it
		mstd::method_event_handler other;
		mstd::method_event_handler copied;
		mstd::method_event_handler moved;
		other += [] {};
		copied += [] {};
		moved += [] {};
		copied += [] {};
		moved += [] {};
		const auto copied_id = copied += [] {};
		const auto moved_id	 = moved += [] {};
		copied				 = other;
		moved				 = std::move(other);
		copied += [] {};
		copied += [] {};
		moved += [] {};
		moved += [] {};
		EXPECT_FALSE(copied.remove_callback(copied_id));
		EXPECT_FALSE(moved.remove_callback(moved_id));

		// a copy has callbacks with the same ids
		const auto id					= copied += [] {};
		mstd::method_event_handler copy = copied;
		EXPECT_TRUE(copy.remove_callback(id));
		EXPECT_FALSE(copy.remove_callback(id));
		EXPECT_TRUE(copied.remove_callback(id));
	}

	TEST(event_handler, empty_id) {
		static_assert(!mstd::event_id() && mstd::event_id { 0, 1 });
		static_assert(!std::is_convertible_v<mstd::event_id, bool> && !std::is_convertible_v<size_t, mstd::event_id>);
		mstd::method_event_handler handler;
		int calls = 0;
		EXPECT_TRUE(static_cast<bool>(handler += [&calls] { ++calls; }));
		EXPECT_FALSE(handler.remove_callback(mstd::event_id()));

		// an empty callback is not added (invoke() threw std::bad_function_call and skipped the next callbacks)
		EXPECT_FALSE(static_cast<bool>(handler.add_callback(nullptr)));
		EXPECT_EQ(handler += std::function<void()>(), mstd::event_id());
		EXPECT_NE(mstd::event_id({ 1, 1 }), mstd::event_id({ 2, 1 }));
		handler += [&calls] { ++calls; };
		EXPECT_NO_THROW(handler());
		EXPECT_EQ(calls, 2);
	}
} // namespace mstd::test
