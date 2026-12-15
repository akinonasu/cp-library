#define PROBLEM "https://judge.yosupo.jp/problem/chromatic_number"
#include "graph/chromatic_number.hpp"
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
	output.println(chromatic_number(n, edges));
}
