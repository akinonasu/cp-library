#ifndef CP_MATH_COUNT_DISTINCT_SUBSEQUENCES_HPP
#define CP_MATH_COUNT_DISTINCT_SUBSEQUENCES_HPP

#include "mint.hpp"
#include <algorithm>
#include <cassert>
#include <cstddef>
#include <vector>

template<class T = mint>
[[nodiscard]] T count_distinct_subsequences(const std::vector<int> &a, int alphabet_size) {
	assert(alphabet_size >= 0);
	std::vector<T> previous(alphabet_size, T(0));
	T total = 1;
	for (int x : a) {
		assert(0 <= x && x < alphabet_size);
		const T extra = total - previous[x];
		previous[x] = total;
		total += extra;
	}
	return total - T(1);
}

template<class T = mint, class Value>
[[nodiscard]] T count_distinct_subsequences(const std::vector<Value> &a) {
	auto values = a;
	std::sort(values.begin(), values.end());
	values.erase(std::unique(values.begin(), values.end()), values.end());
	std::vector<int> ids;
	ids.reserve(a.size());
	for (const auto &x : a) ids.push_back(int(std::lower_bound(values.begin(), values.end(), x) - values.begin()));
	return count_distinct_subsequences<T>(ids, int(values.size()));
}

#endif
