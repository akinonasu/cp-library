#include "graph/chromatic_number.hpp"
#include <algorithm>
#include <bit>
#include <cassert>
#include <numeric>
#include <random>
#include <utility>
#include <vector>

using Edges = std::vector<std::pair<int, int>>;

int reference(int n, const Edges &edges) {
	std::vector<int> adjacent(n);
	for (auto [u, v] : edges) adjacent[u] |= 1 << v, adjacent[v] |= 1 << u;
	std::vector<int> dp(1 << n, n), independent(1 << n);
	independent[0] = 1;
	dp[0] = 0;
	for (int s = 1; s < (1 << n); ++s) {
		int v = std::countr_zero(unsigned(s)), rest = s & (s - 1);
		independent[s] = independent[rest] && !(adjacent[v] & rest);
		for (int t = rest;; t = (t - 1) & rest) {
			if (independent[t | (1 << v)]) dp[s] = std::min(dp[s], dp[rest ^ t] + 1);
			if (!t) break;
		}
	}
	return dp.back();
}

void check(int n, const Edges &edges, int expected) {
	auto original = edges;
	assert(chromatic_number(n, edges) == expected);
	auto color = minimum_vertex_coloring(n, edges);
	assert(int(color.size()) == n && edges == original);
	std::vector<bool> seen(expected);
	for (int c : color) {
		assert(0 <= c && c < expected);
		seen[c] = true;
	}
	assert(std::count(seen.begin(), seen.end(), true) == expected);
	for (auto [u, v] : edges) assert(color[u] != color[v]);
}

int main() {
	for (int n = 0; n <= 6; ++n) {
		for (int mask = 0; mask < (1 << (n * (n - 1) / 2)); ++mask) {
			Edges edges;
			int bit = 0;
			for (int v = 0; v < n; ++v) for (int u = 0; u < v; ++u)
				if ((mask >> bit++) & 1) edges.emplace_back(u, v);
			check(n, edges, reference(n, edges));
		}
	}
	std::mt19937 random(1109);
	for (int i = 0; i < 600; ++i) {
		int n = 7 + i % 5;
		Edges edges;
		for (int v = 0; v < n; ++v) for (int u = 0; u < v; ++u) if (random() % 101 < unsigned(i % 101)) {
			edges.emplace_back(v, u);
			if (random() % 3 == 0) edges.emplace_back(u, v);
		}
		std::shuffle(edges.begin(), edges.end(), random);
		check(n, edges, reference(n, edges));
	}
	for (int n : {31, 32, 33, 63, 64}) {
		check(n, {}, 1);
		Edges complete, bipartite, cycle;
		for (int v = 0; v < n; ++v) {
			cycle.emplace_back(v, (v + 1) % n);
			for (int u = 0; u < v; ++u) {
				complete.emplace_back(u, v);
				if ((u ^ v) & 1) bipartite.emplace_back(u, v);
			}
		}
		check(n, complete, n);
		check(n, bipartite, 2);
		check(n, cycle, 2 + (n & 1));
	}
	Edges path, star;
	for (int v = 1; v < 64; ++v) {
		path.emplace_back(v - 1, v);
		star.emplace_back(v, 0);
	}
	check(64, path, 2);
	check(64, star, 2);
	Edges blocks;
	for (int v = 0; v < 10; ++v) {
		for (int u = 0; u < v; ++u) blocks.emplace_back(u, v);
		int first = 10 + 5 * v;
		blocks.emplace_back(v, first);
		for (int j = first; j < first + 4; ++j) blocks.emplace_back(j, j + 1);
		blocks.emplace_back(first + 4, v);
	}
	check(64, blocks, 10);
	std::vector<int> label(64);
	std::iota(label.begin(), label.end(), 0);
	for (int i = 0; i < 200; ++i) {
		std::shuffle(label.begin(), label.end(), random);
		Edges edges;
		int expected = 1;
		for (int first = 1; first < 64;) {
			int base = random() % first, k = std::min<int>(1 + random() % 7, 64 - first);
			Edges local;
			for (int v = 1; v <= k; ++v) for (int u = 0; u < v; ++u) if (random() & 1) {
				local.emplace_back(u, v);
				int a = label[u ? first + u - 1 : base], b = label[first + v - 1];
				edges.emplace_back(a, b);
				if (random() % 3 == 0) edges.emplace_back(b, a);
			}
			expected = std::max(expected, reference(k + 1, local));
			first += k;
		}
		check(64, edges, expected);
	}
	Edges mycielski{ {0, 1} };
	for (int n = 2, colors = 3; colors <= 5; n = 2 * n + 1, ++colors) {
		auto old = mycielski;
		for (auto [u, v] : old) {
			mycielski.emplace_back(u + n, v);
			mycielski.emplace_back(v + n, u);
		}
		for (int v = n; v < 2 * n; ++v) mycielski.emplace_back(v, 2 * n);
		check(2 * n + 1, mycielski, colors);
	}
	Edges joined = mycielski;
	for (auto [u, v] : mycielski) joined.emplace_back(u + 41, v + 41);
	check(64, joined, 5);
	for (int v = 0; v < 23; ++v) for (int u = 41; u < 64; ++u) joined.emplace_back(v, u);
	check(64, joined, 10);
}
