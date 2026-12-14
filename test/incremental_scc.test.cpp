#define PROBLEM "https://judge.yosupo.jp/problem/incremental_scc"
#include "graph/incremental_scc.hpp"
#include "components/fast_io_bulk.hpp"

int main() {
	FastInput input;
	FastOutput output;
	int n = 0, m = 0;
	input.read(n), input.read(m);
	std::vector<unsigned> weight(n), answers(m);
	read_unsigned(input, weight);
	std::vector<std::pair<int, int>> edges;
	edges.reserve(m);
	read_unsigned_records<2>(input, m, [&](unsigned u, unsigned v) { edges.emplace_back(u, v); });
	constexpr unsigned mod = 998244353;
	unsigned total = 0;
	int at = 0;
	incremental_scc_merges(n, edges, [&](int t, int u, int v) {
		while (at < t) answers[at++] = total;
		total = (total + std::uint64_t(weight[u]) * weight[v]) % mod;
		weight[u] += weight[v];
		if (weight[u] >= mod) weight[u] -= mod;
	});
	while (at < m) answers[at++] = total;
	write_unsigned_records<1>(output, m, [&](std::size_t i) { return std::array{answers[i]}; });
}
