#ifndef GALE_RYSER_HPP
#define GALE_RYSER_HPP

#include <algorithm>
#include <cstddef>
#include <optional>
#include <vector>

[[nodiscard]] inline std::optional<std::vector<std::vector<int>>> gale_ryser(const std::vector<int> &rows, const std::vector<int> &cols) {
	const auto h = rows.size(), w = cols.size();
	std::vector<std::vector<std::size_t>> bucket(h + 1);
	for (std::size_t j = 0; j < w; ++j) {
		if (cols[j] < 0 || std::size_t(cols[j]) > h) return std::nullopt;
		bucket[cols[j]].push_back(j);
	}
	std::vector<std::size_t> order;
	order.reserve(w);
	for (auto i = h; i > 0; --i) order.insert(order.end(), bucket[i].begin(), bucket[i].end());
	auto remaining = cols;
	const auto larger = [&](auto a, auto b) { return remaining[a] > remaining[b]; };
	std::vector<std::vector<int>> result;
	result.reserve(h);
	for (int d : rows) {
		if (d < 0 || std::size_t(d) > order.size()) return std::nullopt;
		auto &row = result.emplace_back(w);
		for (int i = 0; i < d; ++i) {
			row[order[i]] = 1;
			--remaining[order[i]];
		}
		const auto mid = order.begin() + d;
		if (d && mid != order.end() && larger(*mid, mid[-1])) {
			const auto l = std::lower_bound(order.begin(), mid, mid[-1], larger);
			const auto r = std::upper_bound(mid, order.end(), *mid, larger);
			std::rotate(l, mid, r);
		}
		while (!order.empty() && !remaining[order.back()]) order.pop_back();
	}
	if (!order.empty()) return std::nullopt;
	return result;
}

#endif
