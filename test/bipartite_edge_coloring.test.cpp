#define PROBLEM "https://judge.yosupo.jp/problem/bipartite_edge_coloring"
#include "../graph/bipartite_edge_coloring.hpp"
#include "../components/fast_io_bulk.hpp"

int main() {
	FastInput input;
	FastOutput output;
	int l = 0, r = 0, m = 0;
	input.read(l), input.read(r), input.read(m);
	BipartiteEdgeColoring graph(l, r);
	graph.reserve(m);
	read_unsigned_records<2>(input, m, [&](int u, int v) { graph.add_edge(u, v); });
	auto [k, color] = graph.solve();
	output.println(k);
	write_unsigned_records<1>(output, color.size(), [&](std::size_t i) { return std::array<int, 1>{color[i]}; });
}
