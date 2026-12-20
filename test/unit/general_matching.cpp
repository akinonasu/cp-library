#include "graph/general_matching.hpp"
#include <algorithm>
#include <bit>
#include <cassert>
#include <cstdint>
#include <random>
#include <utility>
#include <vector>

int brute(const std::vector<std::uint32_t> &adj) {
	int n = int(adj.size());
	std::vector<signed char> dp(1 << n, -1);
	dp[0] = 0;
	auto solve = [&](auto &&self, unsigned mask) -> int {
		if (dp[mask] != -1) return dp[mask];
		int u = std::countr_zero(mask);
		unsigned rest = mask ^ (1U << u), neighbors = adj[u] & rest;
		int answer = self(self, rest);
		while (neighbors) {
			unsigned bit = neighbors & -neighbors;
			neighbors ^= bit;
			answer = std::max(answer, 1 + self(self, rest ^ bit));
		}
		return dp[mask] = static_cast<signed char>(answer);
	};
	return solve(solve, (1U << n) - 1);
}
void check(GeneralMatching &g, const std::vector<std::vector<unsigned char>> &adj, int expected) {
	int n = int(adj.size());
	assert(g.build() == expected);
	assert(int(g.mate.size()) == n);
	int matched = 0;
	for (int u = 0; u < n; ++u) if (g.mate[u] != -1) {
		int v = g.mate[u];
		assert(0 <= v && v < n && u != v && adj[u][v] && g.mate[v] == u);
		++matched;
	}
	assert(matched == 2 * expected);
	auto pairs = g.edges();
	assert(int(pairs.size()) == expected);
	for (auto [u, v] : pairs) assert(u < v && g.mate[u] == v);
	assert(g.build() == expected);
}
int main() {
	{
		GeneralMatching graph(6);
		assert(graph.size() == 6 && graph.matching_size() == 0);
		assert(graph.maximum_matching().empty());
		graph.add_edge(0, 1);
		assert(graph.matching_size() == 1);
		graph.add_edge(1, 2);
		graph.add_edge(0, 3);
		assert(graph.edges().size() == 1);
		auto pairs = graph.maximum_matching();
		assert(pairs.size() == 2 && graph.matching_size() == 2);
		assert((pairs == std::vector<std::pair<int, int>>{{0, 3}, {1, 2}}));
		graph.add_edge(2, 4);
		graph.add_edge(3, 5);
		assert(graph.matching_size() == 3);
		pairs = graph.maximum_matching();
		assert((pairs == std::vector<std::pair<int, int>>{{0, 1}, {2, 4}, {3, 5}}));
		assert(graph.matching_size() == int(pairs.size()) && graph.edges() == pairs);
		GeneralMatching empty(0);
		assert(empty.size() == 0 && empty.matching_size() == 0);
		assert(empty.maximum_matching().empty());
	}
	for (int n = 0; n <= 6; ++n) {
		int m = n * (n - 1) / 2;
		for (unsigned mask = 0; mask < (1U << m); ++mask) {
			GeneralMatching g(n);
			std::vector<std::uint32_t> bits(n);
			std::vector<std::vector<unsigned char>> adj(n, std::vector<unsigned char>(n));
			int k = 0;
			for (int u = 0; u < n; ++u) for (int v = u + 1; v < n; ++v, ++k) if (mask >> k & 1) {
				g.add_edge(u, v);
				adj[u][v] = adj[v][u] = 1;
				bits[u] |= 1U << v;
				bits[v] |= 1U << u;
			}
			check(g, adj, brute(bits));
		}
	}
	std::mt19937 rng(917323);
	for (int n = 1; n <= 18; ++n) for (int trial = 0; trial < 120; ++trial) {
		GeneralMatching g(n);
		g.reserve(std::size_t(n) * n);
		std::vector<std::uint32_t> bits(n);
		std::vector<std::vector<unsigned char>> adj(n, std::vector<unsigned char>(n));
		std::vector<std::pair<int, int>> edges;
		unsigned density = rng() % 101;
		for (int u = 0; u < n; ++u) for (int v = u + 1; v < n; ++v) if (rng() % 100 < density) edges.emplace_back(u, v);
		std::shuffle(edges.begin(), edges.end(), rng);
		for (auto [u, v] : edges) {
			g.add_edge(u, v);
			adj[u][v] = adj[v][u] = 1;
			bits[u] |= 1U << v;
			bits[v] |= 1U << u;
			if (trial < 8) check(g, adj, brute(bits));
			if (rng() % 5 == 0) g.add_edge(v, u);
		}
		for (int u = 0; u < n; ++u) g.add_edge(u, u);
		check(g, adj, brute(bits));
		auto copy = g;
		check(copy, adj, brute(bits));
	}
	for (int n : {31, 63, 64, 65, 127, 128, 129, 499, 500, 501, 1023, 1024, 1025, 4097}) {
		GeneralMatching g(n);
		std::vector<std::vector<unsigned char>> adj(n, std::vector<unsigned char>(n));
		for (int i = 1; i < n; ++i) {
			g.add_edge(i - 1, i);
			adj[i - 1][i] = adj[i][i - 1] = 1;
		}
		check(g, adj, n / 2);
	}
	for (int n : {32, 64, 128, 500, 1024, 2048, 4096}) {
		GeneralMatching g(n);
		std::vector<std::vector<unsigned char>> adj(n, std::vector<unsigned char>(n));
		auto add = [&](int u, int v) { g.add_edge(u, v); adj[u][v] = adj[v][u] = 1; };
		for (int i = 1; i + 1 < n; i += 2) add(i, i + 1);
		for (int i = 0; i + 1 < n; i += 2) add(i, i + 1);
		for (int i = 0; i + 2 < n; i += 3) add(i, i + 2);
		check(g, adj, n / 2);
	}

	for (bool shared : {false, true}) {
		GeneralMatching g(10);
		std::vector<std::vector<unsigned char>> adj(10, std::vector<unsigned char>(10));
		auto add = [&](int u, int v) { g.add_edge(u, v); adj[u][v] = adj[v][u] = 1; };
		add(1, 2), add(3, 4), add(6, 7), add(8, 9);
		for (int i = 0; i < 400; ++i) add(2, 3);
		add(0, 1), add(4, shared ? 0 : 5);
		check(g, adj, shared ? 4 : 5);
		add(4, 5);
		check(g, adj, 5);
	}
	for (int length : {8, 9, 10}) {
		int n = length + 9;
		GeneralMatching g(n);
		std::vector<std::vector<unsigned char>> adj(n, std::vector<unsigned char>(n));
		std::vector<std::uint32_t> bits(n);
		auto add = [&](int u, int v) {
			g.add_edge(u, v);
			adj[u][v] = adj[v][u] = 1;
			bits[u] |= 1U << v;
			bits[v] |= 1U << u;
		};
		for (int u : {0, 3, n - 3}) add(u, u + 1), add(u + 1, u + 2), add(u + 2, u);
		add(0, 6);
		for (int v = 7; v < n - 3; ++v) add(v - 1, v);
		add(n - 4, 3);
		check(g, adj, brute(bits));
		add(0, 3), add(3, 0), add(2, n - 1);
		check(g, adj, brute(bits));
	}
	{
		constexpr int n = 64;
		GeneralMatching g(n);
		std::vector<std::vector<unsigned char>> adj(n, std::vector<unsigned char>(n));
		for (int u = n - 1; u >= 2; --u) for (int v = u - 1; v >= 0; --v) {
			g.add_edge(u, v);
			adj[u][v] = adj[v][u] = 1;
		}
		check(g, adj, n / 2);
	}
	{
		constexpr int n = 90;
		GeneralMatching g(n);
		std::vector<std::vector<unsigned char>> adj(n, std::vector<unsigned char>(n));
		auto add = [&](int u, int v) { g.add_edge(u, v); adj[u][v] = adj[v][u] = 1; };
		for (int u = 0; u < 30; ++u) for (int v = 30; v < n; ++v) add(u, v);
		check(g, adj, 30);
		add(30, 31);
		check(g, adj, 31);
	}

	for (int n : {129, 513}) {
		GeneralMatching g(n);
		std::vector<std::vector<unsigned char>> adj(n, std::vector<unsigned char>(n));
		auto add = [&](int u, int v) { g.add_edge(u, v); adj[u][v] = adj[v][u] = 1; };
		add(0, 1), add(1, 2), add(2, 0);
		for (int v = 3; v < n; ++v) add(0, v);
		check(g, adj, 2);
		auto copy = g;
		for (int k = 0; k < 7; ++k) {
			add(3 + 2 * k, 4 + 2 * k);
			copy.add_edge(3 + 2 * k, 4 + 2 * k);
			check(g, adj, 3 + k);
			check(copy, adj, 3 + k);
		}
	}

	{
		constexpr int groups = 25;
		constexpr int n = groups * (groups + 1);
		GeneralMatching g(n + 2);
		int offset = 0;
		for (int pairs = 1; pairs <= groups; ++pairs) {
			int length = 2 * pairs;
			for (int i = 1; i + 1 < length; i += 2) g.add_edge(offset + i, offset + i + 1);
			for (int i = 0; i + 1 < length; i += 2) g.add_edge(offset + i, offset + i + 1);
			if (length > 2) {
				g.add_edge(offset, offset + 2);
				g.add_edge(offset + length - 1, offset + length - 3);
			}
			offset += length;
		}
		assert(g.build() == n / 2 && g.mate[n] == -1 && g.mate[n + 1] == -1);
		g.add_edge(n, n + 1);
		assert(g.build() == n / 2 + 1);
	}
	{
		constexpr int n = 100000;
		GeneralMatching g(n + 2);
		for (int v = 1; v + 1 < n; v += 2) g.add_edge(v, v + 1);
		for (int v = 0; v + 1 < n; v += 2) g.add_edge(v, v + 1);
		for (int v = 0; v + 2 < n; v += 3) g.add_edge(v, v + 2);
		g.add_edge(n - 1, n - 3);
		assert(g.build() == n / 2 && g.mate[n] == -1);
		g.add_edge(n, n + 1);
		assert(g.build() == n / 2 + 1);
	}
}
