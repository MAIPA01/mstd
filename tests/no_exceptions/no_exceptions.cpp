// the whole library without exceptions (-fno-exceptions), gtest needs them, so it is a program without it
#include <cstdlib>
#include <mstd/mstd.hpp>
#include <string>

namespace {
	void require(const bool condition) {
			if (!condition) { std::abort(); }
	}
} // namespace

ENUM_CLASS(color, Red, (Green, 5))

int main() {
	mstd::ordered_map<int, std::string> map;
	map[1] = "a";
	map.insert(map.begin(), { 2, "b" });
	map.insert_back({
		{ 1, "c" },
		   { 3, "d" }
	 });
	require(map.size() == 3 && map.at(1) == "c" && map.begin()->first == 2);

	mstd::ordered_set<int> set { 1, 2 };
	set.insert(set.begin(), 2);
	require(set[0] == 2 && set[1] == 1);

	mstd::bimap<int, std::string> bimap;
	bimap.insert({ 1, "a" });
	bimap.insert({ 2, "a" });
	require(bimap.size() == 1 && bimap.at_value(std::string("a")) == 2);

	mstd::stable_vector<int> values { 1, 2 };
	values.erase(0);
	require(values[1] == 2);

	int sum = 0;
	mstd::event_handler<int> event;
	event += [&sum](const int value) { sum += value; };
	event(3);
	require(sum == 3);

	mstd::expected<std::string, int> result = "a";
	mstd::expected<std::string, int> error	= mstd::unexpected(3);
	swap(result, error);
	require(result.error() == 3 && error.value() == "a");

	require(from_string<color>("Green") == color::Green && !from_string<color>("Blue"));
}
