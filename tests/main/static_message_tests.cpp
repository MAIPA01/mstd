#include <gtest/gtest.h>
#include <mstd/static_message.hpp>
#include <pch.hpp>

#include <string_view>

namespace {
	constexpr mstd::utils::static_message long_message() {
		mstd::utils::static_message message;
			for (size_t i = 0; i != 300; ++i) { message = message.append('a'); }
		return message;
	}
} // namespace

TEST(static_message, builds_text_at_compile_time) {
	constexpr auto message = mstd::utils::static_message("index ").append(size_t { 42 }).append(" of ").append('v');
	static_assert(message.size() == 13);
	EXPECT_EQ(std::string_view(message.data(), message.size()), "index 42 of v");
	constexpr auto zero = mstd::utils::static_message().append(size_t { 0 });
	EXPECT_EQ(std::string_view(zero.data(), zero.size()), "0");

	const auto at_run_time = mstd::utils::static_message("id ").append(message.size());
	EXPECT_EQ(std::string_view(at_run_time.data(), at_run_time.size()), "id 13");
}

TEST(static_message, longer_text_is_cut) {
	static_assert(long_message().size() == 255);
	EXPECT_EQ(long_message().size(), 255u);
}
