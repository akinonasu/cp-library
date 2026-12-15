#define PROBLEM "https://judge.yosupo.jp/problem/cycle_detection"
#include "graph/cycle_detection.hpp"
#include "components/fast_io_bulk.hpp"
#include "components/fast_io_output.hpp"

int main() {
	FastInput input;
	FastOutput output;
	int n = 0, m = 0;
	input.read(n), input.read(m);
	std::vector<std::pair<int, int>> edges;
	edges.reserve(m);
	read_unsigned_records<2>(input, m, [&](unsigned u, unsigned v) { edges.emplace_back(u, v); });
	auto cycle = cycle_detection<true>(n, edges);
	if (!cycle) return output.println(-1), 0;
	output.println(cycle->edges.size());
	write_unsigned_records<1>(output, cycle->edges.size(), [&](std::size_t i) { return std::array{cycle->edges[i]}; });
}
