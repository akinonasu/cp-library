#ifndef COUNTING_C4_HPP
#define COUNTING_C4_HPP

#include "../components/undirected_csr.hpp"
#include <algorithm>
#include <bit>
#include "../components/assert.hpp"
#include <cstdint>
#include <limits>
#include <span>
#include <utility>
#include <vector>

namespace counting_c4_detail {
using Edges = std::span<const std::pair<int, int>>;
using Count = std::int64_t;
using Word = std::uint64_t;

template<bool PerEdge>
bool dense(int n, Edges edges, Count *answer, __int128_t &total) {
	if (n > 4096 || Word(n) * n > 8 * edges.size()) return false;
	const int words = (n + 63) / 64;
	std::vector<Word> bits(n * words);
	std::vector<int> degree(n);
	auto row = [&](int u) { return bits.data() + u * words; };
	auto adjacent = [&](int u, int v) { return bool(row(u)[v / 64] >> (v % 64) & 1); };
	for (auto [u, v] : edges) {
		assert(0 <= u && u < n && 0 <= v && v < n);
		if (u == v || adjacent(u, v)) return false;
		row(u)[v / 64] |= Word(1) << (v % 64);
		row(v)[u / 64] |= Word(1) << (u % 64);
		++degree[u], ++degree[v];
	}
	std::vector<std::uint16_t> common;
	std::vector<int> sums;
	if constexpr (PerEdge) {
		common.resize(n * n);
		sums = degree;
		for (int u = 0; u < n; ++u) common[u * n + u] = degree[u];
	}
	Count pairs = 0;
	for (int u = 0; u < n; ++u) {
		for (int v = u + 1; v < n; ++v) {
			int count = 0;
			for (int k = 0; k < words; ++k) count += std::popcount(row(u)[k] & row(v)[k]);
			if constexpr (PerEdge) {
				common[u * n + v] = common[v * n + u] = count;
				sums[u] += count, sums[v] += count;
			} else pairs += count * (count - 1) / 2;
		}
	}
	if constexpr (PerEdge) {
		std::vector<int> head(n, -1), next(edges.size()), sum(n);
		for (int i = 0; i < int(edges.size()); ++i) {
			auto [u, v] = edges[i];
			next[i] = std::exchange(head[std::min(u, v)], i);
		}
		for (int u = 0; u < n; ++u) {
			if (head[u] == -1) continue;
			const bool complement = 2 * degree[u] > n;
			std::fill(sum.begin() + u + 1, sum.end(), 0);
			for (int x = 0; x < n; ++x) if (adjacent(u, x) != complement) {
				const auto *c = common.data() + x * n;
				for (int v = u + 1; v < n; ++v) sum[v] += c[v];
			}
			for (int i = head[u]; i != -1; i = next[i]) {
				int v = edges[i].first ^ edges[i].second ^ u;
				answer[i] = (complement ? sums[v] - sum[v] : sum[v]) - degree[u] - degree[v] + 1;
			}
		}
	} else total = pairs / 2;
	return true;
}

template<bool PerEdge>
__int128_t count(int n, Edges edges, Count *answer) {
	assert(0 <= n && n < std::numeric_limits<int>::max());
	assert(edges.size() <= std::size_t(std::numeric_limits<int>::max() / 2));
	__int128_t total = 0;
	if (n < 4 || edges.size() < 4 || dense<PerEdge>(n, edges, answer, total)) return total;
	UndirectedCSR graph(n, edges);
	std::vector<int> weight(edges.size()), slot(n, -1);
	std::vector<Word> rank(n);
	std::vector<std::pair<int, int>> copies;
	for (int v = 0; v < n; ++v) {
		const int begin = graph.start[v];
		int end = begin;
		for (auto arc : graph[v]) {
			int u = arc.to;
			if (u == v) continue;
			if (slot[u] < begin) {
				slot[u] = end;
				graph.adj[end++] = arc;
			}
			if (v < u) {
				int id = graph.adj[slot[u]].id;
				++weight[id];
				if constexpr (PerEdge) if (arc.id != id) copies.emplace_back(arc.id, id);
			}
		}
		rank[v] = Word(end - begin) << 32 | unsigned(v);
	}
	auto neighbors = [&](int v) { return graph[v].first(rank[v] >> 32); };
	std::vector<Count> paths(n);
	slot.clear();
	for (int u = 0; u < n; ++u) {
		if (rank[u] >> 32 < 2) continue;
		bool repeated = false;
		for (auto [v, i] : neighbors(u)) if (rank[v] < rank[u]) {
			const Count a = weight[i];
			for (auto [w, j] : neighbors(v)) if (rank[w] < rank[u]) {
				const Count ways = a * weight[j];
				if (!paths[w]) slot.push_back(w);
				else if constexpr (PerEdge) repeated = true;
				else total += __int128_t(paths[w]) * ways;
				paths[w] += ways;
			}
		}
		if constexpr (PerEdge) {
			if (repeated) for (auto [v, i] : neighbors(u)) if (rank[v] < rank[u]) {
				const Count a = weight[i];
				Count extra = 0;
				for (auto [w, j] : neighbors(v)) if (rank[w] < rank[u]) {
					const Count b = weight[j], other = paths[w] - a * b;
					extra += other * b;
					answer[j] += other * a;
				}
				answer[i] += extra;
			}
		}
		for (int w : slot) paths[w] = 0;
		slot.clear();
	}
	if constexpr (PerEdge) for (auto [i, j] : copies) answer[i] = answer[j];
	return total;
}
}

[[nodiscard]] inline __int128_t count_c4(int n, std::span<const std::pair<int, int>> edges) {
	return counting_c4_detail::count<false>(n, edges, nullptr);
}

[[nodiscard]] inline std::vector<std::int64_t> count_c4_per_edge(int n, std::span<const std::pair<int, int>> edges) {
	std::vector<std::int64_t> result(edges.size());
	counting_c4_detail::count<true>(n, edges, result.data());
	return result;
}

#endif
