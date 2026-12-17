#include <gtest/gtest.h>
#include <mstd/event_handler.hpp>
#include <pch.hpp>
#include <vector>

namespace mstd::test {
	TEST(EVENTS_EVENT_HANDLER, BASIC_INVOKE) {
		mstd::method_event_handler handler;
		int call_count = 0;

		handler += [&] { call_count++; };
		handler += [&] { call_count++; };

		handler.invoke();
		EXPECT_EQ(call_count, 2);
	}

	TEST(EVENTS_EVENT_HANDLER, ARGUMENT_PASSING) {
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

	TEST(EVENTS_EVENT_HANDLER, REENTRANCY_SAFETY_SELF_REMOVAL) {
		mstd::method_event_handler handler;
		size_t id1;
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

	TEST(EVENTS_EVENT_HANDLER, ORDERED_MAP_EXECUTION_ORDER) {
		mstd::event_handler<std::vector<int>&> handler;

		handler += [](std::vector<int>& v) { v.push_back(1); };
		handler += [](std::vector<int>& v) { v.push_back(2); };
		handler += [](std::vector<int>& v) { v.push_back(3); };

		std::vector<int> results;
		handler.invoke(results);

		const std::vector<int> expected = { 1, 2, 3 };
		EXPECT_EQ(results, expected);
	}

	TEST(EVENTS_EVENT_HANDLER, REMOVE_AND_CLEAR) {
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

	TEST(EVENTS_EVENT_HANDLER, EVERY_CALLBACK_GETS_OWN_ARGUMENTS) {
		mstd::event_handler<std::string> handler;
		std::vector<std::string> received;

			for (size_t i = 0; i != 3; ++i) {
				handler += [&received](std::string&& value) { received.push_back(std::move(value)); };
			}

		handler(std::string("event"));
		ASSERT_EQ(received.size(), 3);
			for (const auto& value : received) { EXPECT_EQ(value, "event"); }
	}

	TEST(EVENTS_EVENT_HANDLER, INVOKE_WITH_LVALUES) {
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

	TEST(EVENTS_EVENT_HANDLER, RVALUE_REFERENCE_ARGUMENTS) {
		mstd::event_handler<std::string&&> handler;
		std::vector<std::string> received;

			for (size_t i = 0; i != 3; ++i) {
				handler += [&received](std::string&& value) { received.push_back(std::move(value)); };
			}

		handler(std::string("event"));
		ASSERT_EQ(received.size(), 3);
			for (const auto& value : received) { EXPECT_EQ(value, "event"); }
	}
} // namespace mstd::test