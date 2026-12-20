#include "../../graph/gomory_hu_tree.hpp"
#include "../../graph/stoer_wagner.hpp"
#include <cassert>
#include <random>

using Graph = GomoryHuTree<int>;

void verify(const Graph &g) {
	int n = g.size();
	auto tree = g.solve();
	assert(int(tree.parent.size()) == n && int(tree.value.size()) == n);
	assert(std::count(tree.parent.begin(), tree.parent.end(), -1) == (n != 0));
	StoerWagner<int> global(n);
	for (auto e : g.edges()) global.add_edge(e.from, e.to, e.cap);
	auto [value, side] = global.solve();
	assert(int(side.size()) == n);
	if (n <= 1) {
		assert(value == 0 && (n == 0 || !side[0]));
		return;
	}
	auto capacity = [&](const std::vector<bool> &part) {
		int sum = 0;
		for (auto [u, v, c] : g.edges()) if (part[u] != part[v]) sum += c;
		return sum;
	};
	std::vector<std::vector<int>> best(n, std::vector<int>(n, INT32_MAX));
	int answer = INT32_MAX;
	for (int mask = 1; mask < 1 << (n - 1); ++mask) {
		int sum = 0;
		for (auto [u, v, c] : g.edges()) if (((mask >> u) ^ (mask >> v)) & 1) sum += c;
		answer = std::min(answer, sum);
		for (int i = 0; i < n; ++i)
			for (int j = i + 1; j < n; ++j)
				if (((mask >> i) ^ (mask >> j)) & 1) best[i][j] = std::min(best[i][j], sum);
	}
	assert(answer == value && capacity(side) == value);
	assert(0 < std::count(side.begin(), side.end(), true) && std::count(side.begin(), side.end(), true) < n);
	for (int i = 0; i < n; ++i) {
		int p = tree.parent[i];
		if (p < 0) assert(tree.value[i] == 0);
		else assert(tree.min_cut_edge(i, p) == i);
		for (int j = i + 1; j < n; ++j) {
			int edge = tree.min_cut_edge(i, j);
			assert(tree.min_cut(i, j) == best[i][j] && tree.value[edge] == best[i][j]);
			auto part = tree.cut_side(j, i);
			assert(part[j] && !part[i] && capacity(part) == best[i][j]);
			for (int v = 0; v < n; ++v) if (tree.parent[v] >= 0)
				assert((part[v] != part[tree.parent[v]]) == (v == edge));
		}
	}
}

template <class Solver>
void overflow() {
	Solver g(3);
	g.reserve(4);
	int id = g.add_edge(0, 1, 255);
	assert(id == 0);
	g.add_edge(0, 1);
	g.add_edge(1, 2, 255);
	g.add_edge(1, 2);
	assert(g.edge_count() == 4 && g.get_edge(0).cap == 255);
	bool failed = false;
	try { g.solve(); } catch (const std::overflow_error &) { failed = true; }
	assert(failed);
	g.clear();
	assert(g.edge_count() == 0 && g.size() == 3);
}

int main() {
	for (int n = 0; n <= 5; ++n)
		for (int mask = 0; mask < 1 << (n * (n - 1) / 2); ++mask) {
			Graph g(n);
			int bit = 0;
			for (int i = 0; i < n; ++i)
				for (int j = 0; j < i; ++j)
					if ((mask >> bit++) & 1) g.add_edge(i, j);
			verify(g);
		}
	std::mt19937 rng(479297);
	for (int i = 0; i < 1200; ++i) {
		int n = 1 + rng() % 9, m = rng() % (4 * n);
		Graph g(n);
		for (int j = 0; j < m; ++j) g.add_edge(rng() % n, rng() % n, rng() % 64);
		verify(g);
	}
	overflow<GomoryHuTree<std::uint8_t>>();
	overflow<StoerWagner<std::uint8_t>>();
	for (int n : {31, 32, 33})
		for (std::uint64_t weight : {std::uint64_t(1), std::uint64_t(1) << 32}) {
			StoerWagner<std::uint64_t> g(n);
			for (int i = 0; i < n; ++i)
				for (int j = 0; j < i; ++j) g.add_edge(i, j, weight);
			auto [value, side] = g.solve();
			int count = std::count(side.begin(), side.end(), true);
			assert(value == (n - 1) * weight && (count == 1 || count == n - 1));
		}
	for (std::uint64_t weight : {std::uint64_t(1) << 32, UINT64_MAX / 3}) {
		GomoryHuTree<std::uint64_t> a(4);
		StoerWagner<std::uint64_t> b(4);
		for (int i = 0; i < 4; ++i)
			for (int j = 0; j < i; ++j) a.add_edge(i, j, weight), b.add_edge(i, j, weight);
		assert(a.solve().min_cut(1, 3) == 3 * weight);
		assert(b.solve().value == 3 * weight);
	}
	for (int round = 0; round < 4; ++round) {
		int n = 260 + round;
		GomoryHuTree<std::uint64_t> a(n);
		StoerWagner<std::uint64_t> b(n);
		auto add = [&](int u, int v) {
			std::uint64_t w = round == 0 ? UINT64_MAX / 160 : rng() % 1000000 + 1;
			a.add_edge(u, v, w);
			b.add_edge(u, v, w);
		};
		for (int i = 0; i < n; ++i) {
			add(i, (i + 1) % n);
			add(i, rng() % n);
		}
		auto tree = a.solve();
		auto [value, side] = b.solve();
		__uint128_t sum = 0;
		for (auto e : b.edges()) if (side[e.from] != side[e.to]) sum += e.cap;
		assert(sum == value);
		std::uint64_t best = UINT64_MAX;
		for (int i = 0; i < n; ++i) if (tree.parent[i] >= 0) best = std::min(best, tree.value[i]);
		assert(best == value);
	}
	for (int n : {300, 30000}) {
		GomoryHuTree a(n);
		StoerWagner b(n);
		for (int i = 0; i < n; ++i) a.add_edge(i, (i + 1) % n), b.add_edge(i, (i + 1) % n);
		if (n == 300) for (int i = 0; i < n; ++i) a.add_edge(i, (i + 7) % n), b.add_edge(i, (i + 7) % n);
		auto tree = a.solve();
		auto [value, side] = b.solve();
		assert(value == (n == 300 ? 4 : 2));
		int count = 0;
		for (auto e : a.edges()) if (side[e.from] != side[e.to]) ++count;
		assert(count == value);
		for (int v = 1; v < n; ++v) assert(tree.min_cut(v, v - 1) == value);
	}
}
