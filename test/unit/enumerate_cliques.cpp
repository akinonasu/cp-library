#include "graph/enumerate_cliques.hpp"
#include <algorithm>
#include <cassert>
#include <cstdint>
#include <numeric>
#include <random>
#include <span>
#include <utility>
#include <vector>

using Edges = std::vector<std::pair<int, int>>;
using Clique = std::vector<int>;
using Cliques = std::vector<Clique>;

void check(int n, const Edges &edges, Cliques expected) {
	for (auto &c : expected) std::sort(c.begin(), c.end());
	std::sort(expected.begin(), expected.end());
	assert(std::adjacent_find(expected.begin(), expected.end()) == expected.end());

	Cliques got;
	std::vector<std::uint64_t> product(n + 1, 1);
	enumerate_cliques(n, edges, [&](std::span<const int> c) {
		assert(!c.empty() && c.size() <= std::size_t(n));
		if (c.size() > 1) {
			assert(!got.empty());
			const auto &previous = got.back();
			assert(previous.size() >= c.size() - 1);
			assert(std::equal(c.begin(), c.end() - 1, previous.begin()));
		}
		product[c.size()] = product[c.size() - 1] * (c.back() + 2);
		std::uint64_t value = 1;
		for (int v : c) value *= v + 2;
		assert(product[c.size()] == value);
		got.emplace_back(c.begin(), c.end());
	});
	assert(got == enumerate_cliques(n, edges));
	for (auto &c : got) std::sort(c.begin(), c.end());
	std::sort(got.begin(), got.end());
	assert(got == expected);
}

void random_graph(std::mt19937 &rng, int size, int n, int density) {
	Clique labels(n);
	std::iota(labels.begin(), labels.end(), 0);
	std::shuffle(labels.begin(), labels.end(), rng);
	Edges edges;
	std::vector<unsigned> adj(size);
	for (int i = 0; i < size; ++i) for (int j = 0; j < i; ++j) {
		if (int(rng() % 100) >= density) continue;
		edges.emplace_back(labels[i], labels[j]);
		adj[i] |= 1u << j;
		adj[j] |= 1u << i;
	}
	std::shuffle(edges.begin(), edges.end(), rng);
	Cliques expected;
	for (unsigned mask = 1; mask < (1u << size); ++mask) {
		Clique c;
		bool ok = true;
		for (int i = 0; i < size; ++i) if (mask >> i & 1) {
			if ((adj[i] & mask) != (mask ^ (1u << i))) {
				ok = false;
				break;
			}
			c.push_back(labels[i]);
		}
		if (ok) expected.push_back(c);
	}
	for (int i = size; i < n; ++i) expected.push_back({labels[i]});
	check(n, edges, expected);
}

void bipartite(int s) {
	Edges edges;
	Cliques expected;
	for (int i = 0; i < 2 * s; ++i) expected.push_back({i});
	for (int i = 0; i < s; ++i) for (int j = 0; j < s; ++j) {
		edges.emplace_back(i, s + j);
		expected.push_back({i, s + j});
	}
	check(2 * s, edges, expected);

	const int right[] = {s, s + s / 2, 2 * s - 1};
	for (int i = 0; i < 3; ++i) for (int j = 0; j < i; ++j) {
		edges.emplace_back(right[i], right[j]);
		expected.push_back({right[i], right[j]});
		for (int v = 0; v < s; ++v) expected.push_back({v, right[i], right[j]});
	}
	expected.push_back({right[0], right[1], right[2]});
	for (int v = 0; v < s; ++v) expected.push_back({v, right[0], right[1], right[2]});
	check(2 * s, edges, expected);
}

int main() {
	std::mt19937 rng(9601);
	for (int size = 0; size <= 12; ++size) {
		for (int density = 0; density <= 100; density += 10) {
			random_graph(rng, size, size, density);
			random_graph(rng, size, 131, density);
		}
	}
	for (int n : {63, 64, 65, 127, 128, 129}) random_graph(rng, 12, n, 50);
	for (int s : {63, 64, 65, 128, 129}) bipartite(s);
}
