// Events: callbacks are called in the order of adding them and can be removed by their ids.
// Output:
// first: 5
// second: 5
// after removing the first one:
// second: 7
#include <mstd/event_handler.hpp>

#include <iostream>

int main() {
	mstd::event_handler<int> on_value;
	const auto first_id = on_value += [](const int value) { std::cout << "first: " << value << '\n'; };
	on_value += [](const int value) { std::cout << "second: " << value << '\n'; };

	on_value(5);
	on_value -= first_id;
	std::cout << "after removing the first one:\n";
	on_value(7);
	return 0;
}
