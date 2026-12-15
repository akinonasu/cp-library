#define PROBLEM "https://judge.yosupo.jp/problem/jump_on_tree"
#include "graph/functional_graph.hpp"
#include "components/fast_io_bulk.hpp"

int main() {
	FastInput input;
	FastOutput output;
	int n = 0, q = 0;
	input.read(n);
	input.read(q);
	std::vector<int> next(n);
	{
		std::vector<int> degree(n), leaves(n);
		read_unsigned_records<2>(input, n - 1, [&](int u, int v) {
			++degree[u], ++degree[v];
			next[u] ^= v, next[v] ^= u;
		});
		int count = 0;
		for (int v = 1; v < n; ++v) if (degree[v] == 1) leaves[count++] = v;
		for (int i = 0; i < count; ++i) {
			int v = leaves[i], p = next[v];
			next[p] ^= v;
			if (--degree[p] == 1 && p) leaves[count++] = p;
		}
	}
	FunctionalGraph tree(std::move(next));
	read_unsigned_records<3>(input, q, [&](int u, int v, int k) {
		int w = tree.lca(u, v), a = tree.depth[u] - tree.depth[w], b = tree.depth[v] - tree.depth[w];
		output.println(k > a + b ? -1 : k <= a ? tree.jump(u, k) : tree.jump(v, a + b - k));
	});
}
