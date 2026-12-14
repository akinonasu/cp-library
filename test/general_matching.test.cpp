#define PROBLEM "https://judge.yosupo.jp/problem/general_matching"
#include "../graph/general_matching.hpp"
#include "../components/fast_io_bulk.hpp"
#include <array>

int main() {
	FastInput in;
	FastOutput out;
	int n = 0, m = 0;
	in.read(n);
	in.read(m);
	GeneralMatching g(n);
	g.reserve(m);
	read_unsigned_records<2>(in, m, [&](int u, int v) { g.add_edge(u, v); });
	out.println(g.build());
	const auto matching = g.edges();
	write_unsigned_records<2>(out, matching.size(), [&](std::size_t i) {
		return std::array{matching[i].first, matching[i].second};
	});
}
