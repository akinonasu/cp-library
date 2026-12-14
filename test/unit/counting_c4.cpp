#include "graph/counting_c4.hpp"
#include <cassert>
#include <random>

using Edges = std::vector<std::pair<int, int>>;

void check(int n, const Edges &edges) {
	std::vector<std::vector<int>> g(n, std::vector<int>(n));
	for (auto [u, v] : edges) if (u != v) ++g[u][v], ++g[v][u];
	auto counts = count_c4_per_edge(n, edges);
	assert(counts.size() == edges.size());
	__int128_t sum = 0;
	for (int i = 0; i < int(edges.size()); ++i) {
		auto [u, v] = edges[i];
		std::int64_t expected = 0;
		if (u != v) {
			for (int x = 0; x < n; ++x) if (x != u && x != v)
				for (int y = 0; y < n; ++y) if (y != x && y != u && y != v)
					expected += std::int64_t(g[v][x]) * g[x][y] * g[y][u];
		}
		assert(counts[i] == expected);
		sum += expected;
	}
	assert(4 * count_c4(n, edges) == sum);
}

int main() {
	check(0, {});
	check(4, { {0, 0}, {1, 0}, {0, 1}, {2, 3}, {3, 0}, {1, 2}, {1, 3}, {0, 2} });
	std::mt19937 rng(111);
	for (int n = 1; n <= 12; ++n) {
		for (int rep = 0; rep < 250; ++rep) {
			Edges edges;
			for (int u = 0; u < n; ++u) for (int v = 0; v < u; ++v)
				if (rng() % 10 < unsigned(rep % 10)) edges.emplace_back(u, v);
			if (rep % 2) for (int i = 0; i < n * 3; ++i) edges.emplace_back(rng() % n, rng() % n);
			std::shuffle(edges.begin(), edges.end(), rng);
			check(n, edges);
		}
	}
	for (int n : {63, 64, 65, 129}) {
		Edges edges;
		for (int i = 0; i < n; ++i) for (int j = 0; j < i; ++j) edges.emplace_back(j, i);
		auto ans = count_c4_per_edge(n, edges);
		for (auto x : ans) assert(x == (n - 2) * (n - 3));
		assert(4 * count_c4(n, edges) == int(edges.size()) * (n - 2) * (n - 3));
	}
	Edges parallel;
	const int m = 100000;
	for (int i = 0; i < 4; ++i) for (int j = 0; j < m; ++j) parallel.emplace_back(i, (i + 1) % 4);
	assert(count_c4(4, parallel) == __int128_t(m) * m * m * m);
	for (auto x : count_c4_per_edge(4, parallel)) assert(x == std::int64_t(m) * m * m);
}
