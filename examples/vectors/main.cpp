// Vectors: arithmetic, swizzling, structured bindings and formatting.
// Output:
// a + b = [5, 7, 9]
// dot = 32, length of a = 3.742
// zyx = [3, 2, 1], uv = [1, 2]
// x = 1, y = 2, z = 3
#include <mstd/vec.hpp>

#include <fmt/format.h>

#include <iostream>

int main() {
	const mstd::ivec3 a(1, 2, 3);
	const mstd::ivec3 b(4, 5, 6);
	std::cout << fmt::format("a + b = {}\n", a + b);
	std::cout << fmt::format("dot = {}, length of a = {:.3f}\n", a.dot(b), mstd::vec3(a).length());
	std::cout << fmt::format("zyx = {}, uv = {}\n", a.swizzle<'z', 'y', 'x'>(), a.swizzle<'u', 'v'>());

	const auto [x, y, z] = a;
	std::cout << "x = " << x << ", y = " << y << ", z = " << z << '\n';
	return 0;
}
