#include "graph/incremental_scc.hpp"
#include <cassert>
#include <numeric>
#include <random>
#include <tuple>

using Edges = std::vector<std::pair<int, int>>;

void check(int n, const Edges &edges) {
	const int m = int(edges.size());
	std::vector<int> expected(m, m), owner(n);
	std::iota(owner.begin(), owner.end(), 0);
	std::vector<std::tuple<int, int, int>> changes;
	incremental_scc_merges(n, edges, [&](int t, int u, int v) { changes.emplace_back(t, u, v); });
	std::size_t at = 0;
	IncrementalSCC graph(n);
	graph.reserve(m);
	assert(graph.size() == n && graph.component_count() == n && graph.edge_count() == 0);
	std::vector<std::vector<bool>> reach(n, std::vector<bool>(n));
	for (int u = 0; u < n; ++u) reach[u][u] = true;
	for (int i = 0; i < m; ++i) {
		auto [u, v] = edges[i];
		bool merged = reach[v][u] && !reach[u][v];
		bool changed = graph.add_edge(u, v);
		assert(changed == merged);
		for (int a = 0; a < n; ++a) if (reach[a][u])
			for (int b = 0; b < n; ++b) if (reach[v][b]) reach[a][b] = true;
		for (int j = 0; j <= i; ++j) if (expected[j] == m && reach[edges[j].second][edges[j].first]) expected[j] = i;
		while (at < changes.size() && std::get<0>(changes[at]) == i) {
			auto [time, a, b] = changes[at++];
			assert(a != b && owner[a] == a && owner[b] == b);
			for (int &x : owner) if (x == b) x = a;
		}
		for (int a = 0; a < n; ++a) {
			int size = 0;
			for (int b = 0; b < n; ++b) {
				bool same = reach[a][b] && reach[b][a];
				assert((owner[a] == owner[b]) == same);
				assert(graph.same(a, b) == same);
				size += same;
			}
			assert(graph.component_size(a) == size);
			assert(graph.leader(graph.leader(a)) == graph.leader(a));
		}
		assert(graph.edge_count() == i + 1 && graph.component_count() == n - int(at));
	}
	assert(at == changes.size());
	assert(incremental_scc(n, edges) == expected);
}

int main() {
	check(0, {});
	check(6, {{2, 0}, {4, 4}, {1, 3}, {4, 5}, {3, 1}, {0, 2}, {5, 4}, {5, 0}});
	check(5, {{2, 3}, {3, 4}, {1, 2}, {4, 1}, {4, 0}, {4, 0}, {0, 1}, {0, 3}});
	std::mt19937 random(27385);
	for (int trial = 0; trial < 250; ++trial) {
		int n = 1 + int(random() % 22);
		Edges edges(random() % 120);
		for (auto &[a, b] : edges) a = random() % n, b = random() % n;
		check(n, edges);
	}
	for (int n : {31, 32, 33, 63, 64, 65}) {
		Edges edges;
		for (int i = 1; i < n; ++i) edges.emplace_back(i - 1, i);
		for (int i = n - 1; i > 0; --i) edges.emplace_back(i, i - 1);
		check(n, edges);
		std::shuffle(edges.begin(), edges.end(), random);
		check(n, edges);
	}
	Edges hierarchy;
	for (int width = 1; width < 64; width *= 2)
		for (int i = 0; i < 64; i += 2 * width) {
			hierarchy.emplace_back(i, i + width);
			hierarchy.emplace_back(i + width, i);
		}
	check(64, hierarchy);
	for (int i = 0; i < 64; ++i) hierarchy.emplace_back(i, i ^ 1);
	check(64, hierarchy);
	const int n = 100000;
	Edges path;
	IncrementalSCC graph(n);
	for (int i = 1; i < n; ++i) {
		path.emplace_back(i - 1, i);
		graph.add_edge(i - 1, i);
	}
	assert(incremental_scc(n, path) == std::vector<int>(n - 1, n - 1));
	path.emplace_back(n - 1, 0);
	graph.add_edge(n - 1, 0);
	assert(graph.component_count() == 1);
	assert(incremental_scc(n, path) == std::vector<int>(n, n - 1));
}
