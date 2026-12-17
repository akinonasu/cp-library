#define PROBLEM "https://judge.yosupo.jp/problem/vertex_add_path_sum"
#include "tree/lca.hpp"
#include "components/fenwick_sum.hpp"
#include "components/fast_io_bulk.hpp"

int main() {
	FastInput input;
	FastOutput output;
	int n = 0, q = 0;
	input.read(n), input.read(q);
	std::vector<long long> values(n);
	int vertex = 0;
	read_unsigned_records<1>(input, n, [&](unsigned value) { values[vertex++] = value; });
	LCA tree(n);
	read_unsigned_records<2>(input, n - 1, [&](unsigned u, unsigned v) { tree.add_edge(u, v); });
	tree.build(n > 1 ? tree.edges.front().first : 0);
	std::vector<long long> difference(n);
	for (int v = 0; v < n; ++v) {
		auto [l, r] = tree.subtree(v);
		difference[l] += values[v];
		if (r < n) difference[r] -= values[v];
	}
	FenwickSum<long long> sums(difference);
	read_unsigned_records<3>(input, q, [&](unsigned type, unsigned u, unsigned x) {
		if (!type) {
			auto [l, r] = tree.subtree(u);
			values[u] += x;
			if (r < n) sums.add_pair(l, x, r, -static_cast<long long>(x));
			else sums.add(l, x);
		} else {
			auto [a, end] = tree.subtree(u);
			auto [b, other_end] = tree.subtree(x);
			if (a > b) {
				std::swap(a, b);
				std::swap(u, x);
				end = other_end;
			}
			if (b < end) {
				output.println(sums.prefix(b + 1) - sums.prefix(a + 1) + values[u]);
			} else {
				int w = tree.lca(u, x);
				int c = tree.subtree(w).first + 1;
				output.println(sums.prefix(a + 1) + sums.prefix(b + 1) - 2 * sums.prefix(c) + values[w]);
			}
		}
	});
}
