#include "graph/general_weighted_matching.hpp"
#include <bit>
#include <climits>
#include <cstdio>
#include <cstdlib>
#include <random>

using Wide = __int128_t;
using Weight = std::int64_t;

void require(bool ok, int line = __builtin_LINE()) {
	if (!ok) { std::fprintf(stderr, "line %d\n", line); std::abort(); }
}

Wide brute(const std::vector<Weight> &weights, int n) {
	std::vector<Wide> dp(std::size_t(1) << n, -1);
	dp[0] = 0;
	auto solve = [&](auto &&self, unsigned mask) -> Wide {
		if (dp[mask] != -1) return dp[mask];
		int u = std::countr_zero(mask);
		unsigned rest = mask ^ (1U << u);
		Wide best = self(self, rest);
		for (unsigned candidates = rest; candidates; candidates &= candidates - 1) {
			int v = std::countr_zero(candidates);
			if (weights[u * n + v] > 0) best = std::max(best, weights[u * n + v] + self(self, rest ^ (1U << v)));
		}
		return dp[mask] = best;
	};
	return solve(solve, (1U << n) - 1);
}

Wide sparse(const std::vector<Weight> &weights, int n) {
	struct Edge { int u, v; Weight w; };
	std::vector<Edge> edges;
	for (int u = 0; u < n; ++u) for (int v = u + 1; v < n; ++v)
		if (weights[u * n + v]) edges.push_back({u, v, weights[u * n + v]});
	if (edges.empty()) return 0;
	std::vector<int> mate(n, -1);
	weighted_matching_detail::sparse_solve(n, edges, mate);
	Wide result = 0;
	for (int u = 0; u < n; ++u) if (mate[u] != -1) {
		int v = mate[u];
		require(0 <= v && v < n && u != v && mate[v] == u && weights[u * n + v] > 0);
		if (u < v) result += weights[u * n + v];
	}
	return result;
}

void check(GeneralWeightedMatching &graph, const std::vector<Weight> &weights, Wide expected) {
	require(graph.build() == expected && graph.weight() == expected);
	int n = graph.size(), count = 0;
	require(int(graph.mate.size()) == n);
	if (n <= 18) require(sparse(weights, n) == expected);
	Wide total = 0;
	for (int u = 0; u < n; ++u) if (graph.mate[u] != -1) {
		int v = graph.mate[u];
		require(0 <= v && v < n && u != v && graph.mate[v] == u && weights[u * n + v] > 0);
		if (u < v) { total += weights[u * n + v]; ++count; }
	}
	require(total == expected && graph.matching_size() == count);
	auto pairs = graph.edges();
	require(int(pairs.size()) == count);
	for (auto [u, v] : pairs) require(u < v && graph.mate[u] == v);
	auto mate = graph.mate;
	require(graph.build() == expected && mate == graph.mate);
}

void check_assignment(const std::vector<Weight> &weights, int n, Wide expected) {
	if (!n) return;
	std::vector<int> w(weights.begin(), weights.end());
	for (bool dense : {false, true}) {
		std::vector<int> mate(n, -1);
		auto price = weighted_matching_detail::assignment(n, w.data(), mate, dense);
		for (int i = 0; i < n; ++i) {
			require(price[i] >= 0);
			for (int j = 0; j < n; ++j) {
				int slack = price[i] + price[j] - 2 * w[i * n + j];
				require(slack >= 0 && (mate[i] != j || !slack));
			}
		}
		weighted_matching_detail::SparseBlossom<int>(n, mate, std::move(price), w.data());
		Wide total = 0;
		for (int u = 0; u < n; ++u) if (mate[u] != -1) {
			int v = mate[u];
			require(0 <= v && v < n && u != v && mate[v] == u && w[u * n + v] > 0);
			if (u < v) total += w[u * n + v];
		}
		require(total == expected);
	}
}

void check_boundaries() {
	constexpr Weight limit = weighted_matching_detail::assignment_weight;
	for (int n : {96, 97, 512, 513}) {
		GeneralWeightedMatching graph(n);
		std::vector<Weight> weights(n * n);
		auto add = [&](int u, int v, Weight w) {
			graph.add_edge(u, v, w);
			weights[u * n + v] = weights[v * n + u] = std::max(weights[u * n + v], w);
		};
		for (int i = 0; i < 96; ++i) for (int j = 0; j < i; ++j)
			add(i, j, i / 3 == j / 3 ? limit : 1);
		check(graph, weights, 32 * limit + 16);
		add(0, 1, limit + 1);
		check(graph, weights, 32 * limit + 17);
		for (Weight w : {Weight(INT_MAX), Weight(INT_MAX) + 1, Weight(1) << 32, (Weight(3) << 32) + 17, Weight(LLONG_MAX)}) {
			add(1, 0, w);
			add(0, 1, w - 1);
			check(graph, weights, Wide(w) + 31 * limit + 16);
		}
		graph.clear();
		check(graph, std::vector<Weight>(n * n), 0);
	}
}

int main() {
	check_boundaries();
	GeneralWeightedMatching empty;
	check(empty, {}, 0); empty.clear(); check(empty, {}, 0);
	for (int n = 0; n <= 4; ++n) {
		int m = n * (n - 1) / 2;
		for (unsigned mask = 0; mask < (1U << (2 * m)); ++mask) {
			GeneralWeightedMatching graph(n);
			std::vector<Weight> weights(n * n);
			int bit = 0;
			for (int u = 0; u < n; ++u) for (int v = u + 1; v < n; ++v, bit += 2) {
				Weight w = (mask >> bit) & 3;
				graph.add_edge(u, v, w); weights[u * n + v] = weights[v * n + u] = w;
			}
			const Wide expected = brute(weights, n);
			check_assignment(weights, n, expected);
			check(graph, weights, expected);
		}
	}
	std::mt19937_64 rng(404902);
	for (int trial = 0; trial < 500; ++trial) {
		std::mt19937_64 sample(990 + trial);
		int n = 2 + int(sample() % 11);
		std::vector<Weight> weights(n * n);
		for (int u = 0; u < n; ++u) for (int v = 0; v < u; ++v) {
			int w = int(sample() % 8);
			if (trial % 2 && w) w = weighted_matching_detail::assignment_weight - w + 1;
			weights[u * n + v] = weights[v * n + u] = w;
		}
		check_assignment(weights, n, brute(weights, n));
	}
	for (int n = 1; n <= 18; ++n) for (int trial = 0; trial < 100; ++trial) {
		GeneralWeightedMatching graph(n);
		std::vector<Weight> weights(n * n);
		unsigned density = rng() % 101;
		for (int u = 0; u < n; ++u) {
			graph.add_edge(u, u, LLONG_MAX);
			for (int v = u + 1; v < n; ++v) if (rng() % 100 < density) {
				Weight w = trial % 4 == 0 ? Weight(rng() >> 1) : trial % 4 == 1 ? Weight(rng() % 1000000000000ULL) : Weight(rng() % 21) - 5;
				graph.add_edge(u, v, w);
				weights[u * n + v] = weights[v * n + u] = std::max<Weight>(0, w);
				graph.add_edge(v, u, w); graph.add_edge(u, v, LLONG_MIN);
			}
		}
		Wide expected = brute(weights, n);
		check(graph, weights, expected);
		if (trial % 10 == 0) {
			auto copy = graph;
			check(copy, weights, expected);
			GeneralWeightedMatching moved(std::move(copy));
			check(copy, {}, 0); copy = std::move(moved); check(moved, {}, 0);
			check(copy, weights, expected);
			GeneralWeightedMatching swapped; copy.swap(swapped); swapped.swap(copy);
			for (int u = 1; u < n; ++u) {
				Weight w = Weight(rng() >> 1);
				copy.add_edge(u - 1, u, w);
				weights[(u - 1) * n + u] = weights[u * n + u - 1] = std::max(weights[u * n + u - 1], w);
				check(copy, weights, brute(weights, n));
			}
			copy.clear(); require(copy.size() == n); check(copy, std::vector<Weight>(n * n), 0);
		}
	}
	GeneralWeightedMatching cardinality(4);
	cardinality.add_edge(0, 1, 1); cardinality.add_edge(1, 2, 3); cardinality.add_edge(2, 3, 1);
	require(cardinality.build() == 3 && cardinality.matching_size() == 1);
	GeneralWeightedMatching pending(2);
	pending.add_edge(0, 1, LLONG_MAX);
	GeneralWeightedMatching moved(std::move(pending)); check(pending, {}, 0);
	check(moved, {0, LLONG_MAX, LLONG_MAX, 0}, LLONG_MAX);
	for (Weight w : {Weight(1), Weight(INT_MAX / 404), Weight(INT_MAX / 404) + 1, Weight(LLONG_MAX / 404), Weight(LLONG_MAX / 404) + 1, Weight(LLONG_MAX)}) {
		GeneralWeightedMatching graph(100);
		std::vector<Weight> weights(10000);
		for (int u = 0; u < 100; ++u) for (int v = u + 1; v < 100; ++v) {
			Weight x = u / 2 == v / 2 || w == 1 ? w : w - 1;
			graph.add_edge(u, v, x); weights[u * 100 + v] = weights[v * 100 + u] = x;
		}
		check(graph, weights, Wide(50) * w);
	}
	for (int n : {32, 57, 128}) for (int trial = 0; trial < 10; ++trial) {
		GeneralWeightedMatching graph(n);
		std::vector<Weight> weights(n * n);
		for (int u = 0; u < n; ++u) for (int v = 0; v < u; ++v) if (rng() % 4) {
			Weight w = trial % 3 == 0 ? 1 + rng() % 29 : trial % 3 == 1 ? 1 + rng() % 1000000 : rng() >> 1;
			graph.add_edge(u, v, w);
			weights[u * n + v] = weights[v * n + u] = w;
		}
		check(graph, weights, sparse(weights, n));
	}
	for (int n : {512, 513}) {
		GeneralWeightedMatching graph(n);
		std::vector<Weight> weights(n * n);
		for (int stage = 0; stage < 2; ++stage) {
			for (int u = 0; u < n; ++u) for (int d : {1, 7}) {
				int v = (u + d) % n;
				Weight w = stage || (d == 1 && u % 2 == 0) ? LLONG_MAX : 1;
				graph.add_edge(u, v, w);
				weights[u * n + v] = weights[v * n + u] = w;
			}
			check(graph, weights, Wide(n / 2) * LLONG_MAX);
			graph.add_edge(1, 0, LLONG_MAX - 1);
			require(graph.weight() == Wide(n / 2) * LLONG_MAX);
		}
	}
	GeneralWeightedMatching large(50000);
	for (int i = 1; i < large.size(); i += 2048) large.add_edge(i, 0, 1);
	large.add_edge(0, 1 + 23 * 2048, LLONG_MAX);
	large.add_edge(2, 3, 7); large.add_edge(3, 4, 7); large.add_edge(4, 2, 7);
	large.add_edge(7, 8, 4); large.add_edge(8, 9, 9); large.add_edge(9, 7, 6);
	GeneralWeightedMatching copy;
	copy = large;
	require(large.build() == Wide(LLONG_MAX) + 16 && large.matching_size() == 3);
	large.clear();
	require(large.build() == 0 && large.edges().empty());
	GeneralWeightedMatching moved_large(std::move(copy));
	check(copy, {}, 0);
	require(moved_large.build() == Wide(LLONG_MAX) + 16);
	for (int i = 1; i < large.size(); ++i) large.add_edge(i - 1, i, 1);
	require(large.build() == large.size() / 2);
	large.add_edge(large.size() - 1, 0, LLONG_MAX);
	require(large.build() == Wide(LLONG_MAX) + large.size() / 2 - 1);
	require(large.mate[0] == large.size() - 1);
}
