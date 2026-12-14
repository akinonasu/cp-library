#define PROBLEM "https://judge.yosupo.jp/problem/maximum_independent_set"
#include "graph/maximum_independent_set.hpp"
#include "components/fast_io.hpp"
#include <utility>
#include <vector>

int main() {
	FastInput input;
	FastOutput output;
	int n = 0, m = 0;
	input.read(n), input.read(m);
	std::vector<std::pair<int, int>> edges(m);
	for (auto &[u, v] : edges) input.read(u), input.read(v);
	auto answer = maximum_independent_set(n, edges);
	output.println(answer.size());
	for (int v : answer) output.write(v), output.write(' ');
	output.write('\n');
}
