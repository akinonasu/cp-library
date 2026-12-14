#include "graph/maximum_clique.hpp"
#include "graph/maximum_independent_set.hpp"
#include <algorithm>
#include <bit>
#include <cassert>
#include <random>
#include <utility>
#include <vector>

using Edges = std::vector<std::pair<int, int>>;

void check(int n, const Edges &edges, int alpha, int omega) {
	auto test = [&](const std::vector<int> &answer, int expected, bool independent) {
		assert(int(answer.size()) == expected);
		assert(std::is_sorted(answer.begin(), answer.end()));
		std::vector<bool> used(n);
		for (int v : answer) {
			assert(0 <= v && v < n && !used[v]);
			used[v] = true;
		}
		std::vector<std::vector<bool>> adjacent(n, std::vector<bool>(n));
		for (auto [u, v] : edges) adjacent[u][v] = adjacent[v][u] = true;
		for (int u : answer) for (int v : answer) if (u < v) assert(adjacent[u][v] != independent);
	};
	test(maximum_independent_set(n, edges), alpha, true);
	test(maximum_clique(n, edges), omega, false);
}

void brute(int n, const Edges &edges) {
	std::vector<unsigned> adj(n);
	for (auto [u, v] : edges) adj[u] |= 1u << v, adj[v] |= 1u << u;
	int alpha = 0, omega = 0;
	for (unsigned mask = 1; mask < 1u << n; ++mask) {
		bool independent = true, clique = true;
		for (unsigned p = mask; p; p &= p - 1) {
			int u = std::countr_zero(p);
			independent &= (adj[u] & mask) == 0;
			clique &= (adj[u] & mask) == (mask ^ (1u << u));
			if (!independent && !clique) break;
		}
		if (independent) alpha = std::max(alpha, std::popcount(mask));
		if (clique) omega = std::max(omega, std::popcount(mask));
	}
	check(n, edges, alpha, omega);
	if (n >= 7) {
		const int total = 131;
		auto dense = edges, sparse = edges;
		for (int i = n; i < total; ++i) {
			for (int j = 0; j < i; ++j) dense.emplace_back(i, j);
			sparse.emplace_back(i, (i - n) % n);
		}
		for (int i = 1; i < n; ++i) sparse.emplace_back(n, i);
		check(total, dense, alpha, omega + total - n);
		assert(int(maximum_clique(total, sparse).size()) == omega + 1);
	}
}

int main() {
	for (int n = 0; n <= 6; ++n) {
		for (unsigned bits = 0; bits < (1u << (n * (n - 1) / 2)); ++bits) {
			Edges edges;
			int k = 0;
			for (int u = 0; u < n; ++u) for (int v = 0; v < u; ++v)
				if (bits >> k++ & 1) edges.emplace_back(u, v);
			brute(n, edges);
		}
	}
	std::mt19937 rng(611);
	for (int t = 0; t < 100; ++t) {
		int n = 7 + int(rng() % 10);
		Edges edges;
		for (int u = 0; u < n; ++u) for (int v = 0; v < u; ++v) {
			if (int(rng() % 100) < t) edges.emplace_back(v, u);
			if (rng() % 30 == 0) edges.emplace_back(u, v);
		}
		brute(n, edges);
	}
	for (int n : {63, 64, 65, 127, 128, 129, 256}) {
		Edges edges;
		check(n, edges, n, 1);
		for (int v = 1; v < n; ++v) edges.emplace_back(v - 1, v);
		check(n, edges, (n + 1) / 2, 2);
		edges.emplace_back(n - 1, 0);
		check(n, edges, n / 2, 2);
		edges.clear();
		for (int u = 0; u < n; ++u) for (int v = 0; v < u; ++v)
			if ((u ^ v) & 1) edges.emplace_back(u, v);
		check(n, edges, (n + 1) / 2, 2);
		edges.clear();
		for (int u = 0; u < n; ++u) for (int v = 0; v < u; ++v) edges.emplace_back(u, v);
		check(n, edges, 1, n);
		edges.clear();
		for (int i = 0; i + 4 < n; i += 5)
			for (int j = 0; j < 5; ++j) edges.emplace_back(i + j, i + (j + 1) % 5);
		check(n, edges, 2 * (n / 5) + n % 5, 2);
		edges.clear();
		for (int i = 0; i < n; ++i) for (int j = 0; j < i; ++j)
			if (i / 5 != j / 5 || i / 5 == n / 5 || (i - j != 1 && i - j != 4))
				edges.emplace_back(i, j);
		check(n, edges, 2, 2 * (n / 5) + n % 5);
	}
}
