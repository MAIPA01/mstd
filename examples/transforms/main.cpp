// Transformations with 4x4 matrices: rotation, scale and translation of a point.
// Output:
// rotated: y = 1.0, length = 1.0
// moved = [10.0, 2.0, 0.0]
#include <mstd/mat.hpp>
#include <mstd/math_functions.hpp>

#include <fmt/format.h>

#include <iostream>

int main() {
	const mstd::vec4 point(1.f, 0.f, 0.f, 1.f);
	const mstd::mat4 rotation = mstd::mat4::rot_z(mstd::pi_v<float> / 2.f);
	const mstd::vec4 rotated  = rotation * point;
	std::cout << fmt::format("rotated: y = {:.1f}, length = {:.1f}\n", rotated.y(), rotated.swizzle<'x', 'y', 'z'>().length());

	const mstd::mat4 transform = mstd::mat4::translation(mstd::vec3(8.f, 2.f, 0.f)) * mstd::mat4::scale(mstd::vec3(2.f));
	std::cout << fmt::format("moved = {:.1f}\n", (transform * point).swizzle<'x', 'y', 'z'>());
	return 0;
}
