#ifndef OFFLINE_RANGE_COUNT_DISTINCT_HPP
#define OFFLINE_RANGE_COUNT_DISTINCT_HPP

#include "flat_hash_map.hpp"
#include "../components/fenwick_bitset.hpp"
#include "../components/fenwick_sum.hpp"
#include <algorithm>
#include <array>
#include <bit>
#include "../components/assert.hpp"
#include <chrono>
#include <cstdint>
#include <functional>
#include <limits>
#include <type_traits>
#include <vector>

template <class T, class Hash = std::hash<T>, class Equal = std::equal_to<T>>
class OfflineRangeCountDistinct {
	struct LastOccurrences {
		const T *input = nullptr;
		std::vector<int> table;
		std::uint64_t salt = std::chrono::steady_clock::now().time_since_epoch().count();
		int shift = 0, count = 0;
		void reserve(std::size_t n) {
			table.resize(std::bit_ceil(std::max<std::size_t>(2, 2 * n)));
			shift = 64 - std::countr_zero(table.size());
		}
		std::size_t index(T key) const {
			return ((std::uint64_t(key) ^ salt) * UINT64_C(11400714819323198485)) >> shift;
		}
		void prefetch(T key) const {
#if defined(__GNUC__) || defined(__clang__)
			__builtin_prefetch(table.data() + index(key));
#else
			(void)key;
#endif
		}
		int &operator[](T key) {
			auto i = index(key);
			while (table[i] && input[table[i] - 1] != key) i = (i + 1) & (table.size() - 1);
			if (!table[i]) ++count;
			return table[i];
		}
		int size() const { return count; }
	};
	std::vector<T> values;
	std::vector<std::array<int, 2>> queries;
  public:
	OfflineRangeCountDistinct() = default;
	explicit OfflineRangeCountDistinct(const std::vector<T> &a) { build(a); }
	void build(const std::vector<T> &a) {
		assert(a.size() <= std::size_t(std::numeric_limits<int>::max()));
		values = a; queries.clear();
	}
	int size() const { return int(values.size()); }
	void reserve(int count) { assert(count >= 0); queries.reserve(count); }
	int add_query(int l, int r) {
		assert(0 <= l && l <= r && r <= size() && queries.size() < std::size_t(std::numeric_limits<int>::max()));
		queries.push_back({l, r});
		return int(queries.size()) - 1;
	}
	std::vector<int> solve() const {
		std::vector<int> result(queries.size());
		if (queries.empty()) return result;
		std::vector<int> ends(std::size_t(size()) + 2);
		std::vector<int> left;
		const std::size_t limit = values.size() / 256;
		int end = 0;
		for (auto [l, r] : queries) {
			end = std::max(end, r);
			if (!ends[l]) {
				ends[l] = 1;
				left.push_back(l);
				if (left.size() > limit) break;
			}
		}
		const bool compressed = left.size() <= limit;
		if (compressed) {
			std::sort(left.begin(), left.end());
			for (int i = 0; i < int(left.size()); ++i) ends[left[i]] = i;
			for (std::size_t i = 0; i < queries.size(); ++i) result[i] = ends[queries[i][0]];
		}
		for (int l : left) ends[l] = 0;
		for (auto query : queries) ++ends[query[1]];
		for (std::size_t i = 1; i < ends.size(); ++i) ends[i] += ends[i - 1];
		std::vector<std::array<int, 2>> order(queries.size());
		using Map = FlatHashMap<T, int, Hash, Equal>;
		constexpr bool packed = sizeof(std::size_t) >= 8 && flat_hash_map_detail::packed<T, int, Hash, Equal>;
		std::conditional_t<packed, LastOccurrences, Map> last;
		if constexpr (packed) last.input = values.data();
		if (compressed) {
			for (int i = 0; i < int(queries.size()); ++i) order[--ends[queries[i][1]]] = {i, result[i]};
			int kinds = int(left.size()), group = 0;
			std::size_t first = left.front();
			last.reserve(end - first);
			FenwickSum<int> repeated(kinds);
			left.push_back(end);
			for (std::size_t r = first; r <= std::size_t(end); ++r) {
				if (r > first) {
					if (r + 16 < values.size()) last.prefetch(values[r + 16]);
					if (int(r) - 1 == left[group]) ++group;
					int &previous = last[values[r - 1]];
					if (previous) repeated.add(kinds - ends[previous - 1], 1);
					previous = int(r);
					ends[r - 1] = group;
				}
				for (int i = ends[r]; i < ends[r + 1]; ++i) {
					auto [id, j] = order[i];
					result[id] = int(r) - left[j] - repeated.prefix(kinds - j);
				}
			}
			return result;
		}
		for (int i = 0; i < int(queries.size()); ++i) order[--ends[queries[i][1]]] = {i, queries[i][0]};
		last.reserve(values.size());
		FenwickBitset positions(size());
		for (std::size_t r = 0; r <= values.size(); ++r) {
			if (r) {
				if (r + 16 < values.size()) last.prefetch(values[r + 16]);
				int &previous = last[values[r - 1]];
				if (previous) positions.set(previous - 1, true);
				previous = r;
			}
			for (int i = ends[r]; i < ends[r + 1]; ++i) {
				auto [id, l] = order[i];
				result[id] = int(last.size()) - l + positions.count(0, l);
			}
		}
		return result;
	}
};

#endif
