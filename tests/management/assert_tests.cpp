#include <gtest/gtest.h>
#include <mstd/assert.hpp>
#include <pch.hpp>
#include <string>

namespace mstd::test {
	struct TestLogger {
		static inline std::vector<std::string> logs;

		static void log(const std::string_view msg) { logs.emplace_back(msg); }

		static void clear() { logs.clear(); }
	};

	class assert_test : public ::testing::Test {
	protected:
		void SetUp() override { TestLogger::clear(); }
	};

	TEST_F(assert_test, logger_is_called_on_failure) {
		bool failed	   = false;
		auto my_logger = [&](const std::string_view msg) {
			failed = true;
			EXPECT_FALSE(msg.empty());
			EXPECT_TRUE(msg.find("1 == 2") != std::string::npos);
		};

		MSTD_LOG_ASSERT_BASE(1 == 2, my_logger);

		EXPECT_TRUE(failed);
	}

	TEST_F(assert_test, format_log_content) {
		std::string captured_msg;
		auto logger = [&](const std::string_view msg) { captured_msg = msg; };

		MSTD_LOG_ASSERT_BASE(2 + 2 == 5, logger);

		EXPECT_NE(captured_msg.find("Assertion failed"), std::string::npos);
		EXPECT_NE(captured_msg.find("2 + 2 == 5"), std::string::npos);
		EXPECT_NE(captured_msg.find("assert_test"), std::string::npos);
	}

	TEST_F(assert_test, format_with_arguments) {
		std::string captured_msg;
		auto logger = [&](const std::string_view msg) { captured_msg = msg; };

		int value	= 42;
		MSTD_LOG_ASSERT_BASE(value == 0, logger, "Value should be 0, but is {}", value);

		EXPECT_NE(captured_msg.find("Value should be 0, but is 42"), std::string::npos);
	}

	TEST_F(assert_test, do_not_log_on_success) {
		bool logger_called = false;
		auto logger		   = [&](const std::string_view) { logger_called = true; };

		MSTD_LOG_ASSERT_BASE(true, logger);

		EXPECT_FALSE(logger_called);
	}

	TEST_F(assert_test, consistency_with_mocked_logger) {
		std::string s  = "test";
		int i		   = 42;
		int call_count = 0;
		auto logger	   = [&](const std::string_view) { call_count++; };

		MSTD_LOG_ASSERT_BASE(!s.empty(), logger);
		MSTD_LOG_ASSERT_BASE(i == 42, logger);

		EXPECT_EQ(call_count, 0);
	}

	TEST_F(assert_test, message_contains_file_name_and_line) {
		std::string captured;
		auto logger = [&](const std::string_view msg) { captured = msg; };

		MSTD_LOG_ASSERT_BASE(false, logger, "value: {}, text: {}", 42, "abc");

		EXPECT_NE(captured.find("assert_tests.cpp"), std::string::npos);
		EXPECT_EQ(captured.find('/'), std::string::npos); // only file name, without directories
		EXPECT_NE(captured.find("message: value: 42, text: abc"), std::string::npos);
	}

	TEST(assert_macro, passing_asserts_with_and_without_message) {
		const int value = 3;
		mstd_assert(value == 3);
		mstd_assert(value == 3, "value: {}", value);
		mstd_assert(value > 0, "positive");
		SUCCEED();
	}

	TEST(main_config, version_macros) {
		// the version of the project in CMake (MSTD_TEST_VERSION_*, tests/CMakeLists.txt)
		EXPECT_STREQ(MSTD_VERSION_STRING, MSTD_TEST_VERSION_STRING);
		static_assert(MSTD_VERSION_INT ==
					  _MSTD_VERSION_TO_INT(MSTD_TEST_VERSION_MAJOR, MSTD_TEST_VERSION_MINOR, MSTD_TEST_VERSION_PATCH));
		EXPECT_STREQ(MSTD_VERSION, MSTD_VERSION_STRING);
#if __cplusplus >= 202'002l || (defined(_MSVC_LANG) && _MSVC_LANG >= 202'002l)
		static_assert(_MSTD_HAS_CXX20);
#endif
	}

	// mstd_assert did nothing outside MSVC
	TEST(assert_regression, failed_assert_writes_to_stderr) {
#if !_MSTD_DEBUG_BUILD && !defined(MSTD_DISABLE_ASSERT_ON_RELEASE)
		testing::internal::CaptureStderr();
		mstd_assert(1 == 2, "value: {}", 42);
		mstd_assert(2 == 3);
		const std::string text = testing::internal::GetCapturedStderr();
		EXPECT_NE(text.find("1 == 2\nmessage: value: 42\n"), std::string::npos) << text;
		EXPECT_NE(text.find("2 == 3\n"), std::string::npos) << text;
#elif _MSTD_DEBUG_BUILD && !defined(_MSC_VER)
		// debug builds stop
		EXPECT_DEATH(mstd_assert(1 == 2, "value: {}", 42), "1 == 2\nmessage: value: 42");
#else
		GTEST_SKIP() << "a window of the C runtime library or a disabled assert";
#endif
	}
} // namespace mstd::test
