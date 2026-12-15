#define PROBLEM "https://judge.yosupo.jp/problem/cycle_detection_undirected"
#include "graph/cycle_detection.hpp"
#include "components/fast_io_bulk.hpp"
#include "components/fast_io_output_values.hpp"

int main() {
	FastInput input;
	FastOutput output;
	int n = 0, m = 0;
	input.read(n), input.read(m);
	std::vector<std::pair<int, int>> edges;
	edges.reserve(m);
	read_unsigned_records<2>(input, m, [&](unsigned u, unsigned v) { edges.emplace_back(u, v); });
	auto cycle = cycle_detection<false>(n, edges);
	if (!cycle) return output.println(-1), 0;
	output.println(cycle->edges.size());
	write_unsigned_values<unsigned>(output, cycle->vertices.size(), [&](std::size_t i) { return cycle->vertices[i]; });
	write_unsigned_values<unsigned>(output, cycle->edges.size(), [&](std::size_t i) { return cycle->edges[i]; });
}
