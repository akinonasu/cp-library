#include "graph/matrix_tree.hpp"
#include <cassert>
#include <random>
#include <utility>
#include <vector>

struct Edge {
	int u, v, weight;
	bool directed;
};

long long enumerate(int n, const std::vector<Edge> &edges, int root, bool inward) {
	std::vector<std::vector<std::pair<int, int>>> parents(n);
	for (auto [u, v, weight, directed] : edges) {
		if (u == v) continue;
		if (inward) std::swap(u, v);
		parents[v].emplace_back(u, weight);
		if (!directed) parents[u].emplace_back(v, weight);
	}
	std::vector<int> parent(n, -1);
	auto choose = [&](auto &&self, int i) -> long long {
		if (i == n) return 1;
		if (i == root) return self(self, i + 1);
		long long sum = 0;
		for (auto [p, w] : parents[i]) {
			int x = p;
			while (parent[x] != -1) x = parent[x];
			if (x == i) continue;
			parent[i] = p;
			sum += w * self(self, i + 1);
			parent[i] = -1;
		}
		return sum;
	};
	return choose(choose, 0);
}

template <class T>
void add(MatrixTree<T> &tree, Edge e) {
	if (e.directed) tree.add_directed_edge(e.u, e.v, e.weight);
	else tree.add_edge(e.u, e.v, e.weight);
}

int main() {
	MatrixTree<> simple(3);
	assert(simple.count() == 0);
	simple.add_edge(0, 1);
	simple.add_edge(1, 2);
	assert(simple.count() == 1);
	simple.add_edge(2, 0);
	assert(simple.count(1) == 3);
	simple.add_edge(2, 0, -1);
	assert(simple.count(1) == 1);
	MatrixTree<> directed(3);
	directed.add_directed_edge(0, 1, 2);
	directed.add_directed_edge(1, 2, 3);
	directed.add_directed_edge(0, 2, 5);
	assert(directed.count(0) == 16);
	assert(directed.count(2, true) == 21);
	assert(directed.count(2) == 0);
	assert(directed.count(0, true) == 0);
	assert(std::move(directed).count(2, true) == 21);
	directed.add_edge(0, 0);
	assert(directed.count() == 1);
	MatrixTree<double> real(2);
	real.add_edge(1, 0, 0.5);
	assert(real.count() == 0.5);

	std::mt19937 rng(991187);
	for (int n = 1; n <= 7; ++n) {
		for (int t = 0; t < 300; ++t) {
			std::vector<Edge> edges(rng() % 15);
			MatrixTree<long long> exact(n);
			MatrixTree mod(n);
			for (auto &e : edges) {
				e = {int(rng() % n), int(rng() % n), int(rng() % 7) - 3, bool(rng() & 1)};
				add(exact, e);
				add(mod, e);
			}
			for (int r = 0; r < n; ++r) {
				for (bool inward : {false, true}) {
					const auto ans = enumerate(n, edges, r, inward);
					assert(exact.count(r, inward) == ans);
					assert(mod.count(r, inward) == mint(ans));
				}
			}
		}
	}
	for (int n : {31, 32, 33, 34, 64, 65, 67, 129}) {
		MatrixTree<> graph(n);
		for (int i = 0; i < n; ++i)
			for (int j = 0; j < i; ++j) graph.add_edge(i, j, -3);
		assert(graph.count(n / 2) == mint(n).pow(n - 2) * mint(-3).pow(n - 1));
		MatrixTree<> path(n);
		for (int i = 1; i < n; ++i) path.add_directed_edge(i - 1, i, i);
		mint product = 1;
		for (int i = 1; i < n; ++i) product *= i;
		assert(path.count() == product);
		assert(path.count(n - 1, true) == product);
		assert(path.count(n - 1) == 0);
		assert(std::move(path).count() == product);
	}
}
