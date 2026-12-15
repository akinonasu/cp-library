#include "flow/max_flow.hpp"
#include <random>

template<class Cap> void check() {
	std::mt19937_64 rng(3668);
	for (int trial = 0; trial < 1500; ++trial) {
		int n = 2 + rng() % 7, m = rng() % 40;
		MaxFlow<Cap> graph(n);
		graph.reserve(m);
		for (int i = 0; i < m; ++i) {
			int u = rng() % n, v = rng() % n;
			Cap c = rng() % 100;
			assert(graph.add_edge(u, v, c) == i);
		}
		auto edges = graph.edges();
		Cap expected = std::numeric_limits<Cap>::max();
		for (int mask = 1; mask < (1 << n); mask += 2) {
			if (mask >> (n - 1) & 1) continue;
			Cap cut = 0;
			for (auto e : edges) if ((mask >> e.from & 1) && !(mask >> e.to & 1)) cut += e.cap;
			expected = std::min(expected, cut);
		}
		Cap limit = rng() % 150;
		assert(graph.flow(0, n - 1, limit) == std::min(expected, limit));
		assert(graph.flow(0, n - 1) == expected - std::min(expected, limit));
		assert(graph.flow(0, n - 1) == 0);
		auto cut = graph.min_cut(0);
		assert(cut[0] && !cut[n - 1]);
		Cap cut_cap = 0;
		std::vector<long long> balance(n);
		for (auto e : graph.edges()) {
			assert(e.flow <= e.cap);
			balance[e.from] += e.flow, balance[e.to] -= e.flow;
			if (cut[e.from] && !cut[e.to]) cut_cap += e.cap;
		}
		assert(cut_cap == expected && balance[0] == static_cast<long long>(expected));
		assert(balance[n - 1] == -static_cast<long long>(expected));
		for (int v = 1; v < n - 1; ++v) assert(balance[v] == 0);
		graph.reset_flow();
		for (auto e : graph.edges()) assert(e.flow == 0);
		assert(graph.flow(0, n - 1) == expected);
		graph.add_edge(0, n - 1, 7);
		assert(graph.flow(0, n - 1) == 7);
		graph.reset_flow();
		graph.change_edge(graph.edge_count() - 1, 11, 0);
		assert(graph.flow(0, n - 1) == expected + 11);
	}
}

template<class Cap> void check_excess() {
	Cap maximum = (std::numeric_limits<Cap>::max)();
	MaxFlow<Cap> graph(8);
	for (int i = 0; i < 3; ++i) graph.add_edge(0, 1, maximum);
	graph.add_edge(1, 7, 7);
	graph.add_edge(0, 0, maximum);
	assert(graph.flow(0, 7, 0) == 0);
	assert(graph.flow(0, 7) == 7);
	assert(graph.flow(0, 7, 0) == 0);
	assert(graph.flow(0, 7) == 0);
	assert(graph.flow(7, 0) == 7);
	assert(graph.flow(0, 7) == 7);
	graph.reset_flow();
	assert(graph.flow(0, 7, 0) == 0);
	assert(graph.flow(0, 7) == 7);
}

template<class Cap> void check_long_paths() {
	const Cap maximum = std::numeric_limits<Cap>::max();
	MaxFlow<Cap> graph(68);
	graph.add_edge(0, 67, 2);
	for (int i = 0; i < 2; ++i) {
		int first = 1 + i * 33;
		graph.add_edge(0, first, maximum);
		for (int j = first; j < first + 32; ++j) graph.add_edge(j, j + 1, maximum);
		graph.add_edge(first + 32, 67, 9);
	}
	assert(graph.flow(0, 67, 5) == 5);
	assert(graph.flow(0, 67) == 15);
	assert(!graph.min_cut(0)[67]);
	assert(graph.flow(67, 0) == 20);
	assert(graph.flow(0, 67) == 20);
	graph.reset_flow();
	assert(graph.flow(0, 67, 8) == 8);
	assert(graph.flow(0, 67, 4) == 4);
	assert(graph.flow(0, 67) == 8);
	graph.reset_flow();
	assert(graph.flow(0, 67) == 20);
}

template<class Cap> void check_terminals() {
	const Cap maximum = std::numeric_limits<Cap>::max();
	MaxFlow<Cap> graph(100);
	for (int i = 1; i < 97; ++i) graph.add_edge(i, i + 1, maximum);
	for (int i = 1; i < 97; ++i) graph.add_edge(i, 98, 1);
	graph.add_edge(0, 1, maximum);
	graph.add_edge(0, 1, maximum);
	graph.add_edge(98, 99, 4);
	assert(graph.flow(0, 99) == 4);
	assert(graph.flow(99, 0, 2) == 2);
	assert(graph.flow(0, 99) == 2);
	graph.add_edge(98, 99, maximum);
	assert(graph.flow(0, 99, 29) == 29);
	assert(graph.flow(0, 99) == 63);
	assert(!graph.min_cut(0)[99]);
	graph.reset_flow();
	assert(graph.flow(0, 98, 33) == 33);
	assert(graph.flow(0, 98) == 63);
	assert(graph.flow(98, 0) == 96);
}

void check_layered() {
	MaxFlow<> graph(66);
	for (int i = 0; i < 65; ++i)
		for (int j = 0; j < 10; ++j) graph.add_edge(i, i + 1, j + 1);
	assert(graph.flow(0, 65) == 55);
	for (int i = 0; i < graph.edge_count(); ++i) {
		auto e = graph.get_edge(i);
		assert(e.from == i / 10 && e.to == e.from + 1);
		assert(e.flow == i % 10 + 1);
	}
	assert(graph.flow(65, 0) == 55);
	graph.add_edge(0, 65, 3);
	assert(graph.flow(0, 65) == 58);
}

int main() {
	check_layered();
	check_terminals<unsigned char>();
	check_terminals<std::int64_t>();
	check_terminals<std::uint64_t>();
	check<int>();
	check<std::int64_t>();
	check<std::uint64_t>();
	check_excess<unsigned char>();
	check_excess<std::uint32_t>();
	check_excess<std::int64_t>();
	check_excess<std::uint64_t>();
	check_long_paths<unsigned char>();
	check_long_paths<std::int64_t>();
	check_long_paths<std::uint64_t>();
	MaxFlow<> chain(300000);
	for (int i = 1; i < chain.size(); ++i) chain.add_edge(i - 1, i, 123);
	assert(chain.flow(0, chain.size() - 1) == 123);
	MaxFlow<> huge(3);
	auto cap = std::numeric_limits<std::int64_t>::max();
	huge.add_edge(0, 1, cap), huge.add_edge(1, 2, cap);
	assert(huge.flow(0, 2) == cap);
	MaxFlow<> overflow(3);
	overflow.add_edge(0, 1, cap), overflow.add_edge(0, 1, cap), overflow.add_edge(1, 2, 7);
	assert(overflow.flow(0, 2) == 7);
	MaxFlow<> exact(3);
	exact.add_edge(0, 1, cap), exact.add_edge(0, 1, cap), exact.add_edge(0, 1, 1);
	exact.add_edge(1, 2, 7);
	assert(exact.flow(0, 2) == 7 && exact.flow(2, 0) == 7);
	MaxFlow<std::uint64_t> full(2);
	auto maximum = (std::numeric_limits<std::uint64_t>::max)();
	full.add_edge(0, 1, maximum);
	assert(full.flow(0, 1) == maximum && full.flow(1, 0) == maximum);
	MaxFlow<> empty;
	assert(empty.size() == 0 && empty.edge_count() == 0 && empty.edges().empty());
}
