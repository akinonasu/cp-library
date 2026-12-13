#ifndef HAVEL_HAKIMI_HPP
#define HAVEL_HAKIMI_HPP

#include <cstddef>
#include <optional>
#include <utility>
#include <vector>

[[nodiscard]] inline std::optional<std::vector<std::pair<int, int>>> havel_hakimi(const std::vector<int> &degree) {
	std::vector<int> head(degree.size(), -1), next(degree.size());
	int high = 0;
	auto push = [&](int v, int d) {
		if (!d) return;
		next[v] = head[d];
		head[d] = v;
		if (high < d) high = d;
	};
	auto pop = [&] {
		const int v = head[high];
		head[high] = next[v];
		while (high && head[high] == -1) --high;
		return v;
	};
	for (std::size_t i = 0; i < degree.size(); ++i) {
		if (degree[i] < 0 || std::size_t(degree[i]) >= degree.size()) return std::nullopt;
		push(int(i), degree[i]);
	}
	std::vector<std::pair<int, int>> edges;
	auto remaining = degree;
	while (high) {
		const int d = high;
		const int v = pop();
		const auto start = edges.size();
		for (int i = 0; i < d; ++i) {
			if (!high) return std::nullopt;
			edges.emplace_back(v, pop());
		}
		for (auto i = start; i < edges.size(); ++i) {
			const int u = edges[i].second;
			push(u, --remaining[u]);
		}
	}
	return edges;
}

#endif
