// Containers: ordered_map keeps the order of insertion, bimap finds keys by values and stable_vector keeps the ids of
// elements after erase.
// Output:
// ordered_map: c=3 a=1 b=2
// bimap: 2 is two, two is 2
// stable_vector: id 0 = 10, id 2 = 30, 2 values, 1 free id
#include <mstd/bimap.hpp>
#include <mstd/ordered_map.hpp>
#include <mstd/stable_vector.hpp>

#include <iostream>
#include <string>

// NOLINTNEXTLINE(bugprone-exception-escape): at() throws only for a missing key
int main() {
	const mstd::ordered_map<std::string, int> map {
		{ "c", 3 },
		   { "a", 1 },
		  { "b", 2 }
	};
	std::cout << "ordered_map:";
		for (const auto& [key, value] : map) { std::cout << ' ' << key << '=' << value; }
	std::cout << '\n';

	const mstd::bimap<int, std::string> names {
		{ 1, "one" },
		 { 2, "two" }
	};
	std::cout << "bimap: 2 is " << names.at(2) << ", two is " << names.at_value("two") << '\n';

	mstd::stable_vector<int> values { 10, 20, 30 };
	values.erase(1);
	std::cout << "stable_vector: id 0 = " << values[0] << ", id 2 = " << values[2] << ", " << values.active_slots() << " values, "
			  << values.empty_slots() << " free id\n";
	return 0;
}
