#include <benchmark/benchmark.h>
#include <cstdint>
#include <map>
#include <mstd/bimap.hpp>
#include <mstd/ordered_map.hpp>
#include <mstd/ordered_set.hpp>
#include <mstd/stable_vector.hpp>
#include <numeric>
#include <random>
#include <unordered_map>
#include <unordered_set>
#include <vector>

namespace {
	// shuffled keys 0..n-1, the same for every benchmark
	std::vector<int> keys(const size_t count) {
		std::vector<int> result(count);
		std::iota(result.begin(), result.end(), 0);
		std::shuffle(result.begin(), result.end(), std::mt19937(42));
		return result;
	}

	template<class Map>
	void insert_pair(Map& map, const int key) {
			if constexpr (std::is_same_v<Map, mstd::ordered_map<int, int>>) { map.insert_back({ key, key }); }
			else { map.insert({ key, key }); }
	}

	template<class Map>
	void BM_map_insert(benchmark::State& state) {
		const auto values = keys(static_cast<size_t>(state.range(0)));
			for (auto _ : state) {
				Map map;
					for (const int key : values) { insert_pair(map, key); }
				benchmark::DoNotOptimize(map);
			}
		state.SetItemsProcessed(state.iterations() * state.range(0));
	}

	template<class Map>
	void BM_map_find(benchmark::State& state) {
		const auto values = keys(static_cast<size_t>(state.range(0)));
		Map map;
			for (const int key : values) { insert_pair(map, key); }
			for (auto _ : state) {
					for (const int key : values) { benchmark::DoNotOptimize(map.find(key)); }
			}
		state.SetItemsProcessed(state.iterations() * state.range(0));
	}

	template<class Map>
	void BM_map_iterate(benchmark::State& state) {
		Map map;
			for (const int key : keys(static_cast<size_t>(state.range(0)))) { insert_pair(map, key); }
			for (auto _ : state) {
				int64_t sum = 0;
					for (const auto& [key, value] : map) { sum += value; }
				benchmark::DoNotOptimize(sum);
			}
		state.SetItemsProcessed(state.iterations() * state.range(0));
	}

	template<class Map>
	void BM_map_erase(benchmark::State& state) {
		const auto values = keys(static_cast<size_t>(state.range(0)));
			for (auto _ : state) {
				state.PauseTiming();
				Map map;
					for (const int key : values) { insert_pair(map, key); }
				state.ResumeTiming();
					for (const int key : values) { map.erase(key); }
				benchmark::DoNotOptimize(map);
			}
		state.SetItemsProcessed(state.iterations() * state.range(0));
	}

	template<class Set>
	void BM_set_insert_find(benchmark::State& state) {
		const auto values = keys(static_cast<size_t>(state.range(0)));
			for (auto _ : state) {
				Set set;
					for (const int key : values) {
							if constexpr (std::is_same_v<Set, mstd::ordered_set<int>>) { set.insert_back(key); }
							else { set.insert(key); }
					}
					for (const int key : values) { benchmark::DoNotOptimize(set.find(key)); }
			}
		state.SetItemsProcessed(state.iterations() * state.range(0));
	}

	void BM_bimap_find_value(benchmark::State& state) {
		const auto values = keys(static_cast<size_t>(state.range(0)));
		mstd::unordered_bimap<int, int> map;
			for (const int key : values) { map.insert({ key, -key }); }
			for (auto _ : state) {
					for (const int key : values) { benchmark::DoNotOptimize(map.find_value(-key)); }
			}
		state.SetItemsProcessed(state.iterations() * state.range(0));
	}

	// erases every second element by id/index and inserts it again
	template<class Vector>
	void BM_vector_erase_insert(benchmark::State& state) {
		const auto count = static_cast<size_t>(state.range(0));
		Vector vector(count, 1);
			for (auto _ : state) {
					for (size_t i = 0; i < vector.size(); i += 2) {
							if constexpr (std::is_same_v<Vector, std::vector<int>>) {
								vector.erase(vector.begin() + static_cast<std::ptrdiff_t>(i));
								vector.insert(vector.begin() + static_cast<std::ptrdiff_t>(i), 1);
							}
							else {
								vector.erase(i);
								vector.insert_at(i, 1);
							}
					}
				benchmark::DoNotOptimize(vector.data());
			}
		state.SetItemsProcessed(state.iterations() * state.range(0) / 2);
	}

	template<class Vector>
	void BM_vector_iterate(benchmark::State& state) {
		const Vector vector(static_cast<size_t>(state.range(0)), 1);
			for (auto _ : state) {
				int64_t sum = 0;
					for (const int value : vector) { sum += value; }
				benchmark::DoNotOptimize(sum);
			}
		state.SetItemsProcessed(state.iterations() * state.range(0));
	}
} // namespace

#define MSTD_BENCHMARK_SIZES ->RangeMultiplier(16)->Range(64, 16384)

BENCHMARK(BM_map_insert<mstd::ordered_map<int, int>>) MSTD_BENCHMARK_SIZES;
BENCHMARK(BM_map_insert<std::unordered_map<int, int>>) MSTD_BENCHMARK_SIZES;
BENCHMARK(BM_map_insert<std::map<int, int>>) MSTD_BENCHMARK_SIZES;
BENCHMARK(BM_map_find<mstd::ordered_map<int, int>>) MSTD_BENCHMARK_SIZES;
BENCHMARK(BM_map_find<std::unordered_map<int, int>>) MSTD_BENCHMARK_SIZES;
BENCHMARK(BM_map_find<std::map<int, int>>) MSTD_BENCHMARK_SIZES;
BENCHMARK(BM_map_iterate<mstd::ordered_map<int, int>>) MSTD_BENCHMARK_SIZES;
BENCHMARK(BM_map_iterate<std::unordered_map<int, int>>) MSTD_BENCHMARK_SIZES;
BENCHMARK(BM_map_iterate<std::map<int, int>>) MSTD_BENCHMARK_SIZES;
BENCHMARK(BM_map_erase<mstd::ordered_map<int, int>>) MSTD_BENCHMARK_SIZES;
BENCHMARK(BM_map_erase<std::unordered_map<int, int>>) MSTD_BENCHMARK_SIZES;
BENCHMARK(BM_map_erase<std::map<int, int>>) MSTD_BENCHMARK_SIZES;
BENCHMARK(BM_set_insert_find<mstd::ordered_set<int>>) MSTD_BENCHMARK_SIZES;
BENCHMARK(BM_set_insert_find<std::unordered_set<int>>) MSTD_BENCHMARK_SIZES;
BENCHMARK(BM_map_find<mstd::unordered_bimap<int, int>>) MSTD_BENCHMARK_SIZES;
BENCHMARK(BM_bimap_find_value) MSTD_BENCHMARK_SIZES;
BENCHMARK(BM_vector_erase_insert<mstd::stable_vector<int>>) MSTD_BENCHMARK_SIZES;
BENCHMARK(BM_vector_erase_insert<std::vector<int>>) MSTD_BENCHMARK_SIZES;
BENCHMARK(BM_vector_iterate<mstd::stable_vector<int>>) MSTD_BENCHMARK_SIZES;
BENCHMARK(BM_vector_iterate<std::vector<int>>) MSTD_BENCHMARK_SIZES;
