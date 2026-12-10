#include <gtest/gtest.h>

#include <cuda_runtime.h>
#include <type_traits>
#include <vector>

#include <mstd/arithmetic.hpp>

namespace mstd::test {
	static_assert(std::is_trivially_copyable_v<vec4> && std::is_trivially_copyable_v<mat4> && std::is_trivially_copyable_v<fquat>,
	  "types have to be trivially copyable to be copied between host and device memory");
	static_assert(sizeof(vec3) == 3 * sizeof(float) && sizeof(mat4) == 16 * sizeof(float) && sizeof(fquat) == 4 * sizeof(float));

	// the same code is used on host and device, results have to be the same
	_MSTD_HOST_DEVICE vec4 transform(const mat4& matrix, const fquat& rotation, const vec4& point) {
		vec3 rotated = vec3(point.x(), point.y(), point.z()).rotated(rotation.v.normalized(), rotation.s);
		rotated		 = (rotated + vec3(saturate(point.w()), fract(1.25f), signum(-point.x()))).clamped(-10.f, 10.f);
		return matrix * vec4(rotated, point.w() * q_rsqrt(4.f));
	}

	__global__ void transform_kernel(const mat4 matrix, const fquat rotation, const vec4* in, vec4* out, const int count) {
		const int i = static_cast<int>((blockIdx.x * blockDim.x) + threadIdx.x);
			if (i < count) { out[i] = transform(matrix, rotation, in[i]); }
	}

	__global__ void mat_kernel(const mat4 matrix, mat4* out, float* det) {
		out[0] = matrix.inverted() * mat4::look_at(vec3(1.f, 2.f, 3.f), vec3(), vec3(0.f, 1.f, 0.f));
		det[0] = matrix.determinant();
	}

	static bool has_cuda_device() {
		int count = 0;
		return cudaGetDeviceCount(&count) == cudaSuccess && count > 0;
	}

	TEST(CUDA_TESTS, VEC_MAT_QUAT_IN_KERNEL) {
			if (!has_cuda_device()) { GTEST_SKIP() << "No CUDA device available"; }

		const mat4 matrix	 = mat4::perspective(1.f, 1.5f, 0.1f, 100.f) * mat4::translation(vec3(1.f, 2.f, 3.f));
		const fquat rotation = fquat::from_euler_angles(vec3(30.f, 45.f, 60.f));
		std::vector<vec4> points(256);
			for (size_t i = 0; i != points.size(); ++i) {
				points[i] = vec4(static_cast<float>(i), -static_cast<float>(i) / 2.f, 1.f, 1.f);
			}

		vec4* in  = nullptr;
		vec4* out = nullptr;
		ASSERT_EQ(cudaMalloc(&in, points.size() * sizeof(vec4)), cudaSuccess);
		ASSERT_EQ(cudaMalloc(&out, points.size() * sizeof(vec4)), cudaSuccess);
		ASSERT_EQ(cudaMemcpy(in, points.data(), points.size() * sizeof(vec4), cudaMemcpyHostToDevice), cudaSuccess);

		transform_kernel<<<4, 64>>>(matrix, rotation, in, out, static_cast<int>(points.size()));
		ASSERT_EQ(cudaDeviceSynchronize(), cudaSuccess);

		std::vector<vec4> results(points.size());
		ASSERT_EQ(cudaMemcpy(results.data(), out, results.size() * sizeof(vec4), cudaMemcpyDeviceToHost), cudaSuccess);
		cudaFree(in);
		cudaFree(out);

			for (size_t i = 0; i != points.size(); ++i) {
				const vec4 expected = transform(matrix, rotation, points[i]);
					for (size_t j = 0; j != 4; ++j) { EXPECT_NEAR(results[i][j], expected[j], 1e-3f); }
			}
	}

	TEST(CUDA_TESTS, MAT_OPERATIONS_IN_KERNEL) {
			if (!has_cuda_device()) { GTEST_SKIP() << "No CUDA device available"; }

		const mat4 matrix = mat4::rot(vec3(1.f, 1.f, 0.f), 0.5f) * mat4::scale(vec3(2.f, 3.f, 4.f));
		mat4* out		  = nullptr;
		float* det		  = nullptr;
		ASSERT_EQ(cudaMalloc(&out, sizeof(mat4)), cudaSuccess);
		ASSERT_EQ(cudaMalloc(&det, sizeof(float)), cudaSuccess);

		mat_kernel<<<1, 1>>>(matrix, out, det);
		ASSERT_EQ(cudaDeviceSynchronize(), cudaSuccess);

		mat4 result;
		float resultDet = 0.f;
		ASSERT_EQ(cudaMemcpy(&result, out, sizeof(mat4), cudaMemcpyDeviceToHost), cudaSuccess);
		ASSERT_EQ(cudaMemcpy(&resultDet, det, sizeof(float), cudaMemcpyDeviceToHost), cudaSuccess);
		cudaFree(out);
		cudaFree(det);

		const mat4 expected = matrix.inverted() * mat4::look_at(vec3(1.f, 2.f, 3.f), vec3(), vec3(0.f, 1.f, 0.f));
		EXPECT_NEAR(resultDet, matrix.determinant(), 1e-3f);
			for (size_t x = 0; x != 4; ++x) {
					for (size_t y = 0; y != 4; ++y) { EXPECT_NEAR(result[x][y], expected[x][y], 1e-4f); }
			}
	}
} // namespace mstd::test
