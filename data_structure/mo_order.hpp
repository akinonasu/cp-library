#ifndef MO_ORDER_HPP
#define MO_ORDER_HPP

#include "../components/radix_sort.hpp"
#include <algorithm>
#include "../components/assert.hpp"
#include <bit>
#include <cmath>
#include <cstdint>
#include <limits>
#include <utility>
#include <vector>

inline std::vector<int> mo_order(const std::vector<std::pair<int, int>>& ranges, int block_size = 0) {
	assert(ranges.size() <= std::size_t(std::numeric_limits<int>::max()) && block_size >= 0);
	if (ranges.empty()) return {};
	int min_l = ranges[0].first, max_l = min_l, min_r = ranges[0].second, max_r = min_r;
	for (auto [l, r] : ranges) {
		assert(0 <= l && l <= r);
		min_l = std::min(min_l, l), max_l = std::max(max_l, l);
		min_r = std::min(min_r, r), max_r = std::max(max_r, r);
	}
	if (!block_size) block_size = std::max(1, int(std::sqrt((double(max_l) - min_l + 1) * (double(max_r) - min_r + 1) / ranges.size())));
	const int width = std::bit_width(unsigned(max_r - min_r));
	const auto build = [&]<class Key>() {
		std::vector<std::pair<Key, int>> keys;
		keys.reserve(ranges.size());
		for (int i = 0; i < int(ranges.size()); ++i) {
			auto [l, r] = ranges[i];
			Key block = (l - min_l) / block_size;
			unsigned right = block & 1 ? max_r - r : r - min_r;
			keys.emplace_back((block << width) | right, i);
		}
		if (keys.size() < 2048) std::sort(keys.begin(), keys.end());
		else stable_radix_sort<11>(keys, [](const auto &x) { return x.first; });
		std::vector<int> order;
		order.reserve(keys.size());
		for (auto [key, i] : keys) { (void)key; order.push_back(i); }
		return order;
	};
	if (width + std::bit_width(unsigned((max_l - min_l) / block_size)) <= 32)
		return build.template operator()<std::uint32_t>();
	return build.template operator()<std::uint64_t>();
}

#endif
