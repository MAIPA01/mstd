// function_view: a non-owning reference to a free function, a member function or a functor (two pointers, no
// allocation).
// Output:
// free function: 10
// member function: 15
// functor: 7
#include <mstd/function_view.hpp>

#include <iostream>

namespace {
	int twice(const int value) { return 2 * value; }

	struct multiplier {
		int factor = 3;

		[[nodiscard]] int multiply(const int value) const { return factor * value; }
	};
} // namespace

int main() {
	const mstd::function_view<int(int)> free_view(mstd::member<&twice>);
	std::cout << "free function: " << free_view(5) << '\n';

	const multiplier times_three;
	const mstd::function_view<int(int) const> member_view(mstd::member<&multiplier::multiply>, times_three);
	std::cout << "member function: " << member_view(5) << '\n';

	const auto add_two		= [](const int value) { return value + 2; };
	const auto functor_view = mstd::make_function_view(add_two);
	std::cout << "functor: " << functor_view(5) << '\n';
	return 0;
}
