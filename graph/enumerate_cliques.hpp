#ifndef ENUMERATE_CLIQUES_HPP
#define ENUMERATE_CLIQUES_HPP

#include "../components/undirected_csr.hpp"
#include <algorithm>
#include <bit>
#include "../components/assert.hpp"
#include <cstdint>
#include <numeric>
#include <span>
#include <utility>
#include <vector>

template<class F>
void enumerate_cliques(int n, std::span<const std::pair<int, int>> edges, F &&visit) {
	using Word = std::uint64_t;
	assert(n >= 0);
	if (!n) return;
	std::vector<int> clique;
	auto emit = [&] { visit(std::span<const int>(clique)); };
	auto small = [&](auto &&self, const int *label, const Word *adj, Word candidates) -> void {
		while (candidates) {
			int i = std::countr_zero(candidates);
			candidates &= candidates - 1;
			clique.push_back(label[i]);
			emit();
			if (Word next = candidates & adj[i]) self(self, label, adj, next);
			clique.pop_back();
		}
	};
	if (n <= 64) {
		Word adj[64] = {};
		int label[64];
		std::iota(label, label + n, 0);
		for (auto [u, v] : edges) {
			assert(0 <= u && u < n && 0 <= v && v < n && u != v);
			if (u > v) std::swap(u, v);
			adj[u] |= Word(1) << v;
		}
		clique.reserve(n);
		return small(small, label, adj, ~Word(0) >> (64 - n));
	}
	UndirectedVertexCSR graph(n, edges);
	std::vector<int> order(n), pos(n), degree(n);
	{
		std::vector<int> first(n);
		for (int v = 0; v < n; ++v) {
			degree[v] = int(graph[v].size());
			assert(degree[v] < n);
			++first[degree[v]];
		}
		std::partial_sum(first.begin(), first.end(), first.begin());
		for (int v = n; v-- > 0;) order[pos[v] = --first[degree[v]]] = v;
		for (int v : order) {
			for (int w : graph[v]) if (degree[w] > degree[v]) {
				int front = first[degree[w]--]++;
				int u = order[front];
				std::swap(order[front], order[pos[w]]);
				std::swap(pos[u], pos[w]);
			}
		}
	}
	int width = 0;
	for (int v : order) {
		int *to = graph.adj.get() + graph.start[v];
		int d = 0;
		for (int w : graph[v]) if (pos[w] > pos[v]) to[d++] = w;
		degree[v] = d;
		width = std::max(width, d);
	}
	clique.reserve(width + 1);
	std::fill(pos.begin(), pos.end(), -1);
	std::vector<Word> table, stack;
	for (int v : order) {
		clique.clear();
		clique.push_back(v);
		emit();
		const int d = degree[v];
		if (!d) continue;
		const int *label = graph.adj.get() + graph.start[v];
		if (d == 1) {
			clique.push_back(label[0]);
			emit();
			continue;
		}
		const int words = (d + 63) / 64;
		table.assign(std::size_t(d) * words, 0);
		for (int i = 0; i < d; ++i) pos[label[i]] = i;
		for (int i = 0; i < d; ++i) {
			int w = label[i];
			for (int x : graph[w].first(degree[w])) {
				int j = pos[x];
				if (j < 0) continue;
				auto [a, b] = std::minmax(i, j);
				table[std::size_t(a) * words + b / 64] |= Word(1) << (b % 64);
			}
		}
		for (int i = 0; i < d; ++i) pos[label[i]] = -1;
		const Word last = ~Word(0) >> ((64 - d % 64) % 64);
		if (words == 1) {
			small(small, label, table.data(), last);
			continue;
		}
		stack.resize(std::size_t(d + 1) * words);
		std::fill_n(stack.data(), words - 1, ~Word(0));
		stack[words - 1] = last;
		auto search = [&](auto &&self, Word *row, int begin) -> void {
			for (int k = begin; k < words; ++k) while (row[k]) {
				int i = 64 * k + std::countr_zero(row[k]);
				row[k] &= row[k] - 1;
				clique.push_back(label[i]);
				emit();
				auto *next = row + words;
				const auto *adj = table.data() + std::size_t(i) * words;
				Word any = 0;
				for (int j = k; j < words; ++j) any |= (next[j] = row[j] & adj[j]);
				if (any) self(self, next, k);
				clique.pop_back();
			}
		};
		search(search, stack.data(), 0);
	}
}

inline std::vector<std::vector<int>> enumerate_cliques(int n, std::span<const std::pair<int, int>> edges) {
	std::vector<std::vector<int>> result;
	enumerate_cliques(n, edges, [&](std::span<const int> clique) { result.emplace_back(clique.begin(), clique.end()); });
	return result;
}

#endif
