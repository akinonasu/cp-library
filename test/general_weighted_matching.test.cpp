#define PROBLEM "https://judge.yosupo.jp/problem/general_weighted_matching"
#include "../components/fast_io_bulk.hpp"
#include "../graph/general_weighted_matching.hpp"

int main() {
	FastInput in;
	FastOutput out;
	int n = 0, m = 0;
	in.read(n), in.read(m);
	GeneralWeightedMatching graph(n);
	read_unsigned_records<3>(in, m, [&](unsigned u, unsigned v, unsigned w) { graph.add_edge(u, v, w); });
	auto weight = graph.build();
	out.write(graph.matching_size()); out.write(' '); out.println(weight);
	for (auto [u, v] : graph.edges()) { out.write(u); out.write(' '); out.println(v); }
}
