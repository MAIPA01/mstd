#include <gtest/gtest.h>
#include <mstd/mstd.hpp>
#include <pch.hpp>

#include <atomic>
#include <string>
#include <thread>
#include <vector>

// one constant object can be used by many threads at once without locks (const member functions do not change shared
// state): every thread reads the same objects and has to get the same results
namespace {
	enum class permission : uint8_t { None = 0, Read = 1, Write = 2, All = 3 };

	[[nodiscard]] constexpr std::string_view to_string(const permission value) noexcept {
			switch (value) {
			case permission::None:	return "None";
			case permission::Read:	return "Read";
			case permission::Write: return "Write";
			case permission::All:	break;
			}
		return "UNKNOWN";
	}

	[[nodiscard]] int twice(const int value) { return 2 * value; }
} // namespace

TEST(thread_safety, constant_objects_from_many_threads) {
	const mstd::ordered_map<std::string, int> map {
		{ "b", 2 },
		   { "a", 1 }
	};
	const mstd::bimap<int, std::string> names {
		{ 1, "one" },
		 { 2, "two" }
	};
	const mstd::stable_vector<int> values { 1, 2, 3 };
	const mstd::mat4 rotation			 = mstd::mat4::rot_z(mstd::pi_v<float> / 2.f);
	const mstd::flags<permission> rights = mstd::flags<permission>(permission::Read) | permission::Write;
	const mstd::function_view<int(int)> view(mstd::member<&twice>);
	const auto event = [] {
		mstd::event_handler<int&> handler;
		handler += [](int& value) { ++value; };
		handler += [](int& value) { value *= 2; };
		return handler;
	}();

	std::atomic<int> failures { 0 };
	std::vector<std::thread> threads;
		for (int t = 0; t != 8; ++t) {
			threads.emplace_back([&] {
				for (int i = 0; i != 1000; ++i) {
					int value = i;
					event(value);
					const bool ok = map.at("a") == 1 && names.at_value("two") == 2 && values.size() == 3 &&
									std::abs((rotation * mstd::vec4(1.f, 0.f, 0.f, 1.f)).y() - 1.f) < 1e-5f &&
									to_string(rights) == "All" && view(i) == 2 * i && value == 2 * (i + 1);
						if (!ok) { ++failures; }
				}
			});
		}
		for (auto& thread : threads) { thread.join(); }
	EXPECT_EQ(failures.load(), 0);
}
