#include "graph/bipartite_edge_coloring.hpp"
#include <algorithm>
#include <cassert>
#include <numeric>
#include <random>

void check(const BipartiteEdgeColoring& graph) {
	auto [k, color] = graph.solve();
	int n = graph.left_size(), m = graph.edge_count();
	assert(int(color.size()) == m);
	std::vector<std::vector<int>> used(n + graph.right_size());
	for (int id = 0; id < m; ++id) {
		auto [u, v] = graph.get_edge(id);
		assert(0 <= color[id] && color[id] < k);
		used[u].push_back(color[id]);
		used[n + v].push_back(color[id]);
	}
	int degree = 0;
	for (auto& row : used) {
		degree = std::max(degree, int(row.size()));
		std::sort(row.begin(), row.end());
		assert(std::adjacent_find(row.begin(), row.end()) == row.end());
	}
	assert(degree == k);
}

void layered(int d) {
	constexpr int width = 32, levels = 128, end = (levels + 1) * width, n = end + width + width / 3;
	const int extra = d == 3 ? 0 : 2 * n;
	BipartiteEdgeColoring graph(n + extra + 1, n + extra);
	auto add = [&](int u, int a, int b, int c) {
		for (int j = 0; j < d / 3; ++j) {
			graph.add_edge(u, a);
			graph.add_edge(u, b);
			graph.add_edge(u, c);
		}
	};
	for (int j = 0; j < width; ++j) add(j, end + j, end + j, j);
	for (int i = 0; i < levels; ++i) {
		for (int j = 0; j < width; ++j) {
			int a = i * width + j, b = i * width + (j ^ (1 << (i % 5)));
			add(a + width, std::min(a, b), std::max(a, b), a + width);
		}
	}
	for (int j = 0; j < width; ++j) {
		int v = end - width + j;
		add(end + j, v, j / 3 < width / 3 ? end + width + j / 3 : end + j, v);
	}
	for (int j = 0; j < width / 3; ++j) {
		int v = end + 3 * j;
		add(end + width + j, v + 1, v + 2, v);
	}
	std::mt19937 rng(22);
	std::vector<int> order(extra);
	std::iota(order.begin(), order.end(), n);
	std::vector<std::pair<int, int>> edges;
	for (int j = 0; j < d; ++j) {
		std::shuffle(order.begin(), order.end(), rng);
		for (int i = 0; i < extra; ++i) edges.emplace_back(n + i, order[i]);
	}
	std::shuffle(edges.begin(), edges.end(), rng);
	for (auto [u, v] : edges) graph.add_edge(u, v);
	check(graph);
}

int main() {
	layered(3);
	layered(21);
	check(BipartiteEdgeColoring(0, 0));
	check(BipartiteEdgeColoring(100, 0));
	BipartiteEdgeColoring example(3, 2);
	example.add_edge(0, 0);
	example.add_edge(0, 1);
	example.add_edge(2, 1);
	check(example);
	auto previous = example.solve();
	example.add_edge(0, 0);
	auto [k, c] = example.solve();
	assert(previous.first == 2 && previous.second.size() == 3);
	assert(k == 3 && c[0] != c[3] && c[1] != c[2]);
	check(example);

	for (int mask = 0; mask < 1 << 12; ++mask) {
		BipartiteEdgeColoring graph(3, 4);
		for (int i = 0; i < 12; ++i) if (mask >> i & 1) graph.add_edge(i / 4, i % 4);
		check(graph);
	}
	std::mt19937 rng(892);
	for (int trial = 0; trial < 1000; ++trial) {
		int l = 1 + rng() % 43, r = 1 + rng() % 57, m = rng() % 873;
		BipartiteEdgeColoring graph(l, r);
		graph.reserve(m);
		for (int i = 0; i < m; ++i) {
			std::pair<int, int> edge{rng() % l, rng() % r};
			int id = graph.add_edge(edge.first, edge.second);
			assert(id == i && graph.get_edge(i) == edge);
		}
		check(graph);
	}
	for (int d : {2, 3, 5, 7, 11, 31, 32, 63, 64, 65, 127, 128, 129, 257, 1025}) {
		const int n = std::min(4096, 48000 / d);
		std::vector<std::pair<int, int>> edges;
		for (int i = 0; i < n; ++i)
			for (int j = 0; j < d; ++j) edges.emplace_back(i, (i + j) % n);
		std::shuffle(edges.begin(), edges.end(), rng);
		BipartiteEdgeColoring graph(n, n);
		for (auto [u, v] : edges) graph.add_edge(u, v);
		check(graph);
	}
	BipartiteEdgeColoring paths(10001, 10001);
	for (int i = 0; i < 10000; ++i) {
		paths.add_edge(i, i);
		if (i) paths.add_edge(i - 1, i);
	}
	paths.add_edge(10000, 10000);
	paths.add_edge(10000, 10000);
	check(paths);
	paths.add_edge(9999, 0);
	check(paths);
	BipartiteEdgeColoring star(1, 64);
	for (int i = 0; i < 1024; ++i) star.add_edge(0, i % 64);
	check(star);
	BipartiteEdgeColoring parallel(2000, 2000);
	for (int i = 0; i < 2000; ++i) {
		parallel.add_edge(i, (i + 1) % 2000);
		parallel.add_edge(i, i);
		parallel.add_edge(i, i);
	}
	check(parallel);
	BipartiteEdgeColoring sparse(100000, 100000);
	for (int i = 0; i < 100000; ++i) sparse.add_edge(0, i);
	for (int i = 1; i < 100000; ++i) sparse.add_edge(i, i - 1);
	check(sparse);
}
