#include "components/incremental_tree_union.hpp"
#include <cassert>
#include <random>
#include <vector>

int main() {
	std::mt19937 rng(463876);
	for (int shape = 0; shape < 4; ++shape) {
		const int n = 10000;
		matching_detail::IncrementalTreeUnion tree(n);
		std::vector<int> parent(n + 1);
		std::vector<bool> linked(n + 1);
		for (int v = 1; v <= n; ++v) {
			int p = shape == 0 ? v - 1 : shape == 1 ? 0 : shape == 2 ? v / 2 : int(rng() % v);
			assert(tree.find(v) == v);
			tree.grow(p, v);
			parent[v] = p;
			for (int i = 0; i < 4; ++i) {
				int u = 1 + rng() % v;
				if (!linked[u]) {
					tree.link(u);
					linked[u] = true;
				}
				u = rng() % (v + 1);
				int root = u;
				while (linked[root]) root = parent[root];
				assert(tree.find(u) == root);
			}
		}
		for (int v = 1; v <= n; ++v) if (!linked[v]) tree.link(v);
		for (int v = n; v >= 0; --v) assert(tree.find(v) == 0);
		tree.reset();
		for (int v = 0; v <= n; ++v) assert(tree.find(v) == v);
		for (int v = 2; v <= n; v += 2) {
			tree.grow(v - 2, v);
			if (v > 2) tree.link(v);
			assert(tree.find(v) == 2 && tree.find(v - 1) == v - 1);
		}
		tree.reset();
		for (int v = 0; v <= n; ++v) assert(tree.find(v) == v);
	}
}
