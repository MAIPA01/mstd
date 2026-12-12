#include <benchmark/benchmark.h>
#include <array>
#include <functional>
#include <mstd/function_view.hpp>

namespace {
	int add(const int a, const int b) noexcept { return a + b; }

	struct accumulator {
		int sum = 0;

		int add(const int value) noexcept { return sum += value; }
	};

	template<class Callable>
	void call_in_loop(benchmark::State& state, const Callable& callable) {
		int value = 0;
			for (auto _ : state) {
				benchmark::DoNotOptimize(value = callable(value, 1));
				benchmark::ClobberMemory();
			}
	}

	void BM_free_function_pointer(benchmark::State& state) {
		int (*volatile ptr)(int, int) noexcept = &add; // volatile: no inlining
		call_in_loop(state, ptr);
	}

	void BM_free_function_std_function(benchmark::State& state) {
		const std::function<int(int, int)> func = &add;
		call_in_loop(state, func);
	}

	void BM_free_function_function_view(benchmark::State& state) {
		const mstd::function_view<int(int, int)> view = &add;
		call_in_loop(state, view);
	}

	void BM_lambda_std_function(benchmark::State& state) {
		int offset								= 1;
		const std::function<int(int, int)> func = [&offset](const int a, const int b) { return a + b + offset; };
		call_in_loop(state, func);
	}

	void BM_lambda_function_view(benchmark::State& state) {
		int offset									  = 1;
		const auto lambda							  = [&offset](const int a, const int b) { return a + b + offset; };
		const mstd::function_view<int(int, int)> view = lambda;
		call_in_loop(state, view);
	}

	void BM_member_std_function(benchmark::State& state) {
		accumulator acc;
		const std::function<int(int)> func = [&acc](const int value) { return acc.add(value); };
		call_in_loop(state, [&func](const int, const int b) { return func(b); });
	}

	void BM_member_function_view(benchmark::State& state) {
		accumulator acc;
		const mstd::function_view<int(int)> view(mstd::member<&accumulator::add>, &acc);
		call_in_loop(state, [&view](const int, const int b) { return view(b); });
	}

	void BM_copy_std_function(benchmark::State& state) {
		int offset								= 1;
		const std::function<int(int, int)> func = [&offset, big = std::array<int, 8> {}](const int a, const int b) {
			return a + b + offset + big[0];
		};
			for (auto _ : state) {
				std::function<int(int, int)> copy = func;
				benchmark::DoNotOptimize(copy);
			}
	}

	void BM_copy_function_view(benchmark::State& state) {
		int offset		  = 1;
		const auto lambda = [&offset, big = std::array<int, 8> {}](const int a, const int b) { return a + b + offset + big[0]; };
		const mstd::function_view<int(int, int)> view = lambda;
			for (auto _ : state) {
				mstd::function_view<int(int, int)> copy = view;
				benchmark::DoNotOptimize(copy);
			}
	}
} // namespace

BENCHMARK(BM_free_function_pointer);
BENCHMARK(BM_free_function_std_function);
BENCHMARK(BM_free_function_function_view);
BENCHMARK(BM_lambda_std_function);
BENCHMARK(BM_lambda_function_view);
BENCHMARK(BM_member_std_function);
BENCHMARK(BM_member_function_view);
BENCHMARK(BM_copy_std_function);
BENCHMARK(BM_copy_function_view);
