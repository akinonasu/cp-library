#define PROBLEM "https://judge.yosupo.jp/problem/bipartitematching"
#include "../graph/bipartite_graph.hpp"
#include "../components/fast_io_bulk.hpp"
#include <array>

int main() {
	FastInput in;
	FastOutput out;
	int l = 0, r = 0, m = 0;
	in.read(l), in.read(r), in.read(m);
	std::vector<std::pair<int, int>> edges;
	edges.reserve(m);
	read_unsigned_records<2>(in, m, [&](int u, int v) { edges.emplace_back(u, l + v); });
	BipartiteGraph graph(l + r, edges);
	auto matching = graph.maximum_matching();
	auto independent = graph.maximum_independent_set();
	auto cover = graph.minimum_vertex_cover();
	assert(independent.size() + matching.size() == std::size_t(l + r) && cover.size() == matching.size());
	std::vector<unsigned char> selected(std::size_t(l + r));
	for (int v : independent) {
		assert(0 <= v && v < l + r && !selected[v]);
		selected[v] = 1;
	}
	for (auto [u, v] : edges) assert(!selected[u] || !selected[v]);
	for (int v : cover) {
		assert(0 <= v && v < l + r && !selected[v]);
		selected[v] = 1;
	}
	for ([[maybe_unused]] int used : selected) assert(used);
	out.println(matching.size());
	write_unsigned_records<2>(out, matching.size(), [&](std::size_t i) {
		auto [u, v] = matching[i];
		if (u >= l) std::swap(u, v);
		return std::array{u, v - l};
	});
}
