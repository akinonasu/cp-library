#include "graph/complement_connected_components.hpp"
#include <random>

void check(ComplementConnectedComponents &graph) {
	int n = graph.n;
	std::vector<std::vector<bool>> edge(n, std::vector<bool>(n));
	for (auto [u, v] : graph.edges) edge[u][v] = edge[v][u] = true;
	std::vector<int> label(n, -1);
	int count = 0;
	for (int s = 0; s < n; ++s) if (label[s] < 0) {
		std::vector<int> queue{s};
		label[s] = count++;
		for (std::size_t i = 0; i < queue.size(); ++i)
			for (int v = 0; v < n; ++v) if (label[v] < 0 && !edge[queue[i]][v]) {
				label[v] = label[s];
				queue.push_back(v);
			}
	}
	graph.build();
	assert(graph.component_count() == count);
	auto groups = graph.groups();
	assert(int(groups.size()) == count);
	std::vector<int> seen(n);
	for (int c = 0; c < count; ++c) {
		assert(!groups[c].empty());
		assert(std::ranges::equal(graph.group(c), groups[c]));
		for (int v : groups[c]) {
			assert(v >= 0 && v < n && !seen[v]);
			seen[v] = 1;
			assert(graph.component[v] == c);
		}
	}
	for (int i = 0; i < n; ++i) {
		assert(seen[i]);
		for (int j = 0; j < n; ++j) assert(graph.same(i, j) == (label[i] == label[j]));
	}
}

int main() {
	for (int n = 0; n <= 6; ++n) {
		for (int mask = 0; mask < (1 << (n * (n - 1) / 2)); ++mask) {
			ComplementConnectedComponents graph(n);
			int bit = 0;
			for (int i = 0; i < n; ++i)
				for (int j = 0; j < i; ++j)
					if (mask >> bit++ & 1) graph.add_edge(i, j);
			check(graph);
		}
	}
	std::mt19937 rng(9873);
	for (int n : {1, 2, 63, 64, 65, 127, 128, 129, 257}) {
		ComplementConnectedComponents graph(n);
		check(graph);
		for (int i = 1; i < n; ++i) graph.add_edge(0, i);
		check(graph);
		for (int i = 0; i < n; ++i) {
			graph.add_edge(i, i);
			for (int j = 0; j < i; ++j) if (i / 11 != j / 11 || rng() % 2) {
				auto id = graph.add_edge(i, j);
				assert(id + 1 == int(graph.edges.size()));
				if (rng() % 3 == 0) graph.add_edge(j, i);
			}
		}
		check(graph);
		for (int i = 0; i < n; ++i)
			for (int j = 0; j < i; ++j) graph.add_edge(i, j);
		check(graph);
		check(graph);
	}
}
