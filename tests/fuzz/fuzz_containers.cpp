// libFuzzer target: random operations on containers compared with simple reference models
#include <fuzzer/FuzzedDataProvider.h>
#include <algorithm>
#include <cstdint>
#include <cstdlib>
#include <iterator>
#include <map>
#include <mstd/bimap.hpp>
#include <mstd/ordered_map.hpp>
#include <mstd/ordered_set.hpp>
#include <mstd/stable_vector.hpp>
#include <utility>
#include <vector>

namespace {
	void require(const bool condition) {
			if (!condition) { std::abort(); }
	}

	using pair_t = std::pair<uint8_t, uint8_t>;

	template<class Container, class Model>
	void require_same_order(const Container& container, const Model& model) {
		require(container.size() == model.size() && std::equal(container.begin(), container.end(), model.begin()));
	}

	// moves (or adds) the element found by it right before the position where
	template<class Model>
	void insert_before(Model& model, const typename Model::iterator it, const size_t where,
	  const typename Model::value_type& value) {
		const auto from = static_cast<size_t>(std::distance(model.begin(), it));
		const size_t to = from < where ? where - 1 : where;
			if (it != model.end()) { model.erase(it); }
		model.insert(model.begin() + static_cast<std::ptrdiff_t>(to), value);
	}

	void ordered_map_ops(FuzzedDataProvider& data) {
		mstd::ordered_map<uint8_t, uint8_t> map;
		std::vector<pair_t> model;
		const auto find_key = [&](const uint8_t key) {
			return std::find_if(model.begin(), model.end(), [&](const pair_t& p) { return p.first == key; });
		};
			while (data.remaining_bytes() >= 3) {
				const auto op	 = data.ConsumeIntegralInRange<int>(0, 3);
				const auto key	 = data.ConsumeIntegral<uint8_t>();
				const auto value = data.ConsumeIntegral<uint8_t>();
				const auto it	 = find_key(key);
					switch (op) {
					case 0: // insert_back: an existing key is moved to the end and gets the new value
						map.insert_back({ key, value });
							if (it != model.end()) { model.erase(it); }
						model.emplace_back(key, value);
						break;
						case 1: { // insert before where: an existing key is moved there
							const size_t where = value % (model.size() + 1);
							map.insert(std::next(map.cbegin(), static_cast<std::ptrdiff_t>(where)), { key, value });
							insert_before(model, it, where, { key, value });
							break;
						}
					case 2:
						map.erase(key);
							if (it != model.end()) { model.erase(it); }
						break;
					default:
						require(map.contains(key) == (it != model.end()));
						require(it == model.end() || (map.at(key) == it->second && map.find(key)->second == it->second));
						break;
					}
				require_same_order(map, model);
			}
	}

	void ordered_set_ops(FuzzedDataProvider& data) {
		mstd::ordered_set<uint8_t> set;
		std::vector<uint8_t> model;
			while (data.remaining_bytes() >= 3) {
				const bool insert  = data.ConsumeBool();
				const auto value   = data.ConsumeIntegral<uint8_t>();
				const size_t where = data.ConsumeIntegral<uint8_t>() % (model.size() + 1);
				const auto it	   = std::find(model.begin(), model.end(), value);
					if (insert) {
						set.insert(std::next(set.begin(), static_cast<std::ptrdiff_t>(where)), value);
						insert_before(model, it, where, value);
					}
					else {
						set.erase(value);
							if (it != model.end()) { model.erase(it); }
					}
				require_same_order(set, model);
				require(set.contains(value) == insert);
			}
	}

	void bimap_ops(FuzzedDataProvider& data) {
		mstd::bimap<uint8_t, uint8_t> map;
		std::vector<pair_t> model;
			while (data.remaining_bytes() >= 3) {
				const auto op	 = data.ConsumeIntegralInRange<int>(0, 2);
				const auto key	 = data.ConsumeIntegral<uint8_t>();
				const auto value = data.ConsumeIntegral<uint8_t>();
					if (op == 0) { // insert replaces pairs with the same key or the same value
						map.insert({ key, value });
							if (std::find(model.begin(), model.end(), pair_t(key, value)) == model.end()) {
								model.erase(std::remove_if(model.begin(), model.end(),
											  [&](const pair_t& p) { return p.first == key || p.second == value; }),
								  model.end());
								model.emplace_back(key, value);
							}
					}
					else if (op == 1) {
						map.erase(key);
						model.erase(std::remove_if(model.begin(), model.end(), [&](const pair_t& p) { return p.first == key; }),
						  model.end());
					}
					else {
						map.erase_value(value);
						model.erase(std::remove_if(model.begin(), model.end(),
									  [&](const pair_t& p) { return p.second == value; }),
						  model.end());
					}
				require_same_order(map, model);
					for (const auto& [k, v] : model) { require(map.at(k) == v && map.at_value(v) == k); }
			}
	}

	void stable_vector_ops(FuzzedDataProvider& data) {
		mstd::stable_vector<uint8_t> vector;
		std::map<size_t, uint8_t> model; // id -> value
			while (data.remaining_bytes() >= 3) {
				const auto op	 = data.ConsumeIntegralInRange<int>(0, 2);
				const size_t id	 = data.ConsumeIntegralInRange<size_t>(0, 31);
				const auto value = data.ConsumeIntegral<uint8_t>();
					if (op == 0) {
						const size_t next_id = vector.get_next_id();
						vector.insert(value);
						model[next_id] = value;
					}
					else if (op == 1) {
						vector.insert_at(id, value);
						model[id] = value;
					}
					else if (vector.has_value(id)) {
						const auto position = std::distance(vector.begin(), vector.get(id));
						require(std::distance(vector.begin(), vector.erase(id)) == position); // the value moved into the gap
						model.erase(id);
					}
				require(vector.active_slots() == model.size());
					for (const auto& [model_id, model_value] : model) {
						require(vector.has_value(model_id) && vector.at(model_id) == model_value);
					}
			}
	}
} // namespace

extern "C" int LLVMFuzzerTestOneInput(const uint8_t* bytes, const size_t size) {
	FuzzedDataProvider data(bytes, size);
		switch (data.ConsumeIntegralInRange<int>(0, 3)) {
		case 0:	 ordered_map_ops(data); break;
		case 1:	 ordered_set_ops(data); break;
		case 2:	 bimap_ops(data); break;
		default: stable_vector_ops(data); break;
		}
	return 0;
}
