#include "graph/cycle_detection.hpp"
#include <cassert>
#include <random>

using Edges = std::vector<std::pair<int, int>>;

template<bool Directed>
bool naive(int n, const Edges &edges) {
	for (int skip = 0; skip < int(edges.size()); ++skip) {
		auto [target, source] = edges[skip];
		std::vector<bool> seen(n);
		seen[source] = true;
		for (int step = 1; step < n; ++step) {
			for (int i = 0; i < int(edges.size()); ++i) if (i != skip) {
				auto [u, v] = edges[i];
				if (seen[u]) seen[v] = true;
				if (!Directed && seen[v]) seen[u] = true;
			}
		}
		if (seen[target]) return true;
	}
	return false;
}

template<bool Directed>
void check(int n, const Edges &edges, bool expected) {
	auto cycle = cycle_detection<Directed>(n, edges);
	assert(bool(cycle) == expected);
	if (!cycle) return;
	const auto &[vertices, ids] = *cycle;
	assert(!ids.empty() && ids.size() == vertices.size());
	std::vector<bool> vertex(n), edge(edges.size());
	for (std::size_t i = 0; i < ids.size(); ++i) {
		int u = vertices[i], v = vertices[(i + 1) % ids.size()], id = ids[i];
		assert(0 <= u && u < n && !vertex[u]);
		assert(0 <= id && id < int(edges.size()) && !edge[id]);
		vertex[u] = edge[id] = true;
		assert(edges[id] == std::pair(u, v) || (!Directed && edges[id] == std::pair(v, u)));
	}
}

void test(int n, const Edges &edges) {
	check<true>(n, edges, naive<true>(n, edges));
	check<false>(n, edges, naive<false>(n, edges));
}

int main() {
	test(0, {});
	test(1, { {0, 0} });
	test(2, { {0, 1}, {0, 1} });
	test(2, { {0, 1}, {1, 0} });
	test(9, { {1, 2}, {2, 0}, {0, 1}, {0, 3}, {3, 4}, {4, 5}, {5, 3}, {7, 5} });
	std::mt19937 rng(257);
	for (int n = 1; n <= 14; ++n) {
		for (int r = 0; r < 500; ++r) {
			Edges edges;
			for (int k = int(rng() % (3 * n)); k > 0; --k) {
				int u = rng() % n, v = rng() % n;
				if (r % 3 == 0 && u >= v) continue;
				edges.emplace_back(u, v);
			}
			test(n, edges);
		}
	}
	const int n = 500000;
	Edges edges;
	for (int i = 1; i < n; ++i) edges.emplace_back(i - 1, i);
	check<true>(n, edges, false);
	check<false>(n, edges, false);
	edges.emplace_back(n - 1, 0);
	check<true>(n, edges, true);
	check<false>(n, edges, true);
}
