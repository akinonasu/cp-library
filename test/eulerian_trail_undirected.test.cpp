#define PROBLEM "https://judge.yosupo.jp/problem/eulerian_trail_undirected"
#include "graph/eulerian_trail.hpp"
#include "components/fast_io_bulk.hpp"
#include "components/fast_io_output_values.hpp"

int main() {
	FastInput input;
	FastOutput output;
	int cases = 0;
	input.read(cases);
	while (cases--) {
		int n = 0, m = 0;
		input.read(n), input.read(m);
		UndirectedEulerianTrail graph(n);
		graph.reserve(m);
		if (m) read_unsigned_records<2>(input, m, [&](unsigned u, unsigned v) { graph.add_edge(u, v); });
		auto result = graph.solve();
		if (!result) { output.println("No"); continue; }
		output.println("Yes");
		write_unsigned_values<unsigned>(output, result->vertices.size(), [&](std::size_t i) { return result->vertices[i]; });
		write_unsigned_values<unsigned>(output, result->edges.size(), [&](std::size_t i) { return result->edges[i]; });
		if (!m) output.write('\n');
	}
}
