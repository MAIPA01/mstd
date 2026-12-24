// Id manager: returned ids are reused, the smallest free id first.
// Output:
// ids: 0 1 2
// after returning 1: 1 3
#include <mstd/id_manager.hpp>

#include <iostream>

int main() {
	mstd::id_manager ids;
	const auto first  = ids.get_next_id();
	const auto second = ids.get_next_id();
	const auto third  = ids.get_next_id();
	std::cout << "ids: " << first << ' ' << second << ' ' << third << '\n';

	ids.return_id(second);
	const auto reused = ids.get_next_id();
	std::cout << "after returning 1: " << reused << ' ' << ids.get_next_id() << '\n';
	return 0;
}
