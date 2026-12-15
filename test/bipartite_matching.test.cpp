#define PROBLEM "https://judge.yosupo.jp/problem/bipartitematching"
#include "../graph/bipartite_matching.hpp"
#include "../components/fast_io_bulk.hpp"
#include <array>

int main() {
	FastInput in;
	FastOutput out;
	int l = 0, r = 0, m = 0;
	in.read(l), in.read(r), in.read(m);
	BipartiteMatching graph(l, r);
	graph.reserve(m);
	read_unsigned_records<2>(in, m, [&](int u, int v) { graph.add_edge(u, v); });
	out.println(graph.build());
	const auto matching = graph.edges();
	write_unsigned_records<2>(out, matching.size(), [&](std::size_t i) {
		return std::array{matching[i].first, matching[i].second};
	});
}
