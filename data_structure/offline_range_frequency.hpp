#ifndef OFFLINE_RANGE_FREQUENCY_HPP
#define OFFLINE_RANGE_FREQUENCY_HPP

#include "flat_hash_map.hpp"
#include "../components/fenwick_bitset.hpp"
#include <algorithm>
#include <array>
#include "../components/assert.hpp"
#include <functional>
#include <limits>
#include <vector>

template <class T, class Hash = std::hash<T>, class Equal = std::equal_to<T>>
class OfflineRangeFrequency {
	struct Event { int value, first, last, answer; };
	FlatHashMap<T, int, Hash, Equal> ids;
	std::vector<int> initial, current;
	std::vector<Event> events;
	int answers = 0;
	int identify(const T &value) {
		const auto before = ids.size();
		int &id = ids[value];
		if (before != ids.size()) {
			assert(before < std::size_t(std::numeric_limits<int>::max()));
			id = int(before);
		}
		return id;
	}
  public:
	OfflineRangeFrequency() = default;
	explicit OfflineRangeFrequency(const std::vector<T> &values) { build(values); }
	void build(const std::vector<T> &values) {
		assert(values.size() <= std::size_t(std::numeric_limits<int>::max()));
		ids.clear(); ids.reserve(values.size());
		initial.clear(); initial.reserve(values.size());
		for (const auto &value : values) initial.push_back(identify(value));
		current = initial;
		events.clear(); answers = 0;
	}
	int size() const { return int(initial.size()); }
	void reserve(int operations) { assert(operations >= 0); events.reserve(std::size_t(operations) * 2); }
	void set(int p, const T &value) {
		assert(0 <= p && p < size());
		int id = identify(value);
		if (current[p] == id) return;
		events.push_back({current[p], p, 0, -2});
		events.push_back({id, p, 0, -1});
		current[p] = id;
	}
	int add_query(int l, int r, const T &value) {
		assert(0 <= l && l <= r && r <= size() && answers < std::numeric_limits<int>::max());
		if (auto it = ids.find(value); it != ids.end()) events.push_back({it->second, l, r, answers});
		return answers++;
	}
	std::vector<int> solve() const {
		std::vector<int> result(answers);
		if (!answers || std::none_of(events.begin(), events.end(), [](auto event) { return event.answer >= 0; })) return result;
		if (std::none_of(events.begin(), events.end(), [](auto event) { return event.answer < 0; })) {
			if (ids.size() * 16 >= initial.size()) {
				std::vector<int> start(ids.size() + 1);
				for (int v : initial) ++start[v];
				if (*std::max_element(start.begin(), start.end()) <= 64) {
					for (std::size_t i = 1; i < start.size(); ++i) start[i] += start[i - 1];
					std::vector<int> positions(initial.size());
					for (int i = 0; i < size(); ++i) positions[--start[initial[i]]] = i;
					for (auto event : events) {
						int total = 0;
						for (int j = start[event.value]; j < start[event.value + 1]; ++j)
							total += unsigned(positions[j] - event.first) < unsigned(event.last - event.first);
						result[event.answer] = total;
					}
					return result;
				}
			}
			std::vector<std::uint32_t> ends(std::size_t(size()) + 2);
			for (auto event : events) { ++ends[event.first]; ++ends[event.last]; }
			for (std::size_t i = 1; i < ends.size(); ++i) ends[i] += ends[i - 1];
			std::vector<std::array<int, 2>> grouped(events.size() * 2);
			for (auto event : events) {
				grouped[--ends[event.first]] = {event.value, -event.answer - 1};
				grouped[--ends[event.last]] = {event.value, event.answer + 1};
			}
			std::vector<int> counts(ids.size());
			for (std::size_t r = 0; r <= initial.size(); ++r) {
				if (r) ++counts[initial[r - 1]];
				for (auto i = ends[r]; i < ends[r + 1]; ++i) {
					auto [value, signed_id] = grouped[i];
					if (signed_id > 0) result[signed_id - 1] += counts[value];
					else result[-signed_id - 1] -= counts[value];
				}
			}
			return result;
		}
		struct Action { int first, last, answer; };
		const auto m = ids.size();
		std::vector<std::size_t> starts(m + 1);
		std::vector<unsigned char> queried(m);
		for (auto event : events) if (event.answer >= 0) queried[event.value] = 1;
		for (int v : initial) starts[v] += queried[v];
		for (auto event : events) starts[event.value] += queried[event.value];
		for (int v : current) starts[v] += queried[v];
		for (std::size_t i = 1; i <= m; ++i) starts[i] += starts[i - 1];
		std::vector<Action> grouped(starts[m]);
		for (int i = 0; i < size(); ++i) {
			int v = current[i];
			if (queried[v]) grouped[--starts[v]] = {i, 0, -2};
		}
		for (auto it = events.rbegin(); it != events.rend(); ++it) {
			if (queried[it->value]) grouped[--starts[it->value]] = {it->first, it->last, it->answer};
		}
		for (int i = 0; i < size(); ++i) {
			int v = initial[i];
			if (queried[v]) grouped[--starts[v]] = {i, 0, -1};
		}
		FenwickBitset frequencies(size());
		for (auto event : grouped) {
			if (event.answer < 0) frequencies.set(event.first, event.answer == -1);
			else result[event.answer] = frequencies.count(event.first, event.last);
		}
		return result;
	}
};

#endif
