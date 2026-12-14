#define PROBLEM "https://judge.yosupo.jp/problem/counting_c4"
#include "graph/counting_c4.hpp"
#include "components/fast_io_bulk.hpp"

int main() {
	FastInput input;
	FastOutput output;
	int n = 0, m = 0;
	input.read(n), input.read(m);
	std::vector<std::pair<int, int>> edges;
	edges.reserve(m);
	read_unsigned_records<2>(input, m, [&](unsigned u, unsigned v) { edges.emplace_back(u, v); });
	for (auto x : count_c4_per_edge(n, edges)) {
		output.write(x);
		output.write(' ');
	}
	output.write('\n');
}
