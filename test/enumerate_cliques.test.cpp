#define PROBLEM "https://judge.yosupo.jp/problem/enumerate_cliques"
#include "graph/enumerate_cliques.hpp"
#include "components/fast_io.hpp"
#include "math/mint.hpp"

int main() {
	FastInput input;
	FastOutput output;
	int n = 0, m = 0;
	input.read(n), input.read(m);
	std::vector<mint> weights(n), product(n + 1);
	for (auto &x : weights) {
		unsigned v = 0;
		input.read(v);
		x = mint::raw(v);
	}
	std::vector<std::pair<int, int>> edges(m);
	for (auto &[u, v] : edges) input.read(u), input.read(v);
	product[0] = 1;
	mint sum;
	enumerate_cliques(n, edges, [&](std::span<const int> clique) {
		sum += product[clique.size()] = product[clique.size() - 1] * weights[clique.back()];
	});
	output.println(sum.val());
}
