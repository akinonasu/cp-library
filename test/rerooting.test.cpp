#define PROBLEM "https://judge.yosupo.jp/problem/tree_path_composite_sum"
#include "tree/rerooting.hpp"
#include "components/fast_io_bulk.hpp"
#include "components/fast_io_output_values.hpp"
#include "math/mint.hpp"

using Data = std::pair<mint, mint>;
std::vector<mint> a, b, c;
Data merge(Data x, Data y) { return {x.first + y.first, x.second + y.second}; }
Data e() { return {0, 0}; }
Data put_edge(Data x, int id) { return {x.first * b[id] + x.second * c[id], x.second}; }
Data put_vertex(Data x, int v) { return {x.first + a[v], x.second + 1}; }

int main() {
	FastInput input;
	FastOutput output;
	int n = 0;
	input.read(n);
	RerootingDP<Data, Data, merge, e, put_edge, put_vertex> tree(n);
	a.resize(n), b.resize(n - 1), c.resize(n - 1);
	int vtx = 0;
	read_unsigned_records<1>(input, n, [&](unsigned x) { a[vtx++] = mint::raw(x); });
	int id = 0;
	read_unsigned_records<4>(input, n - 1, [&](unsigned u, unsigned v, unsigned x, unsigned y) {
		b[id] = mint::raw(x), c[id] = mint::raw(y);
		tree.add_edge(u, v, id, id);
		++id;
	});
	tree.build();
	auto answer = tree.reroot();
	write_unsigned_values<unsigned>(output, answer.size(), [&](std::size_t i) { return answer[i].first.val(); });
}
