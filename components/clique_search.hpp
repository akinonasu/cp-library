#ifndef CP_LIBRARY_CLIQUE_SEARCH_HPP
#define CP_LIBRARY_CLIQUE_SEARCH_HPP

#include "undirected_csr.hpp"
#include <algorithm>
#include <bit>
#include <cassert>
#include <cstddef>
#include <cstdint>
#include <limits>
#include <memory>
#include <span>
#include <stdexcept>
#include <utility>
#include <vector>

namespace clique_search_detail {
using Word = std::uint64_t;
using Edges = std::span<const std::pair<int, int>>;

struct Small {
	Word adj[64]{}, answer = 0;
	int best = 0;

	void expand(Word candidates, Word chosen, int depth) {
		if (depth > best) best = depth, answer = chosen;
		if (depth + std::popcount(candidates) <= best) return;
		Word branch = candidates;
		for (int color = depth; color < best; ++color) {
			Word available = branch;
			while (available) {
				int v = std::countr_zero(available);
				branch ^= Word(1) << v;
				available = (available & (available - 1)) & ~adj[v];
			}
			if (!branch) return;
		}
		while (branch) {
			int v = std::countr_zero(branch);
			Word bit = Word(1) << v;
			branch &= branch - 1;
			candidates ^= bit;
			expand(candidates & adj[v], chosen | bit, depth + 1);
		}
	}
};

template<class AddEdges>
std::vector<int> search(int n, bool independent, AddEdges add_edges) {
	if (n <= 64) {
		Small s;
		add_edges([&](int u, int v) { s.adj[u] |= Word(1) << v; });
		if (independent)
			for (int i = 0; i < n; ++i) s.adj[i] = ~(s.adj[i] | (Word(1) << i));
		const Word full = ~Word(0) >> (64 - n);
		Word answer = 0, remaining = full;
		while (remaining) {
			Word visit = remaining & -remaining, component = visit;
			while (visit && component != remaining) {
				Word next = remaining & ~component & ~s.adj[std::countr_zero(visit)];
				component |= next;
				visit = (visit & (visit - 1)) | next;
			}
			remaining &= ~component;
			s.answer = 0;
			for (Word left = component; left; left &= s.adj[std::countr_zero(left)])
				s.answer |= left & -left;
			s.best = std::popcount(s.answer);
			s.expand(component, 0, 0);
			answer |= s.answer;
		}
		std::vector<int> result;
		result.reserve(std::popcount(answer));
		for (; answer; answer &= answer - 1) result.push_back(std::countr_zero(answer));
		return result;
	}

	const std::size_t width = (std::size_t(n) + 63) / 64;
	if (std::size_t(n) + 1 > std::vector<Word>().max_size() / width / 3)
		throw std::length_error("clique search");
	auto memory = std::make_unique_for_overwrite<Word[]>((3 * std::size_t(n) + 3) * width);
	auto row = [&](std::size_t i) { return memory.get() + i * width; };
	std::fill(row(0), row(n), Word(0));
	add_edges([&](int u, int v) { row(u)[v / 64] |= Word(1) << (v % 64); });
	if (independent) {
		for (int i = 0; i < n; ++i) row(i)[i / 64] |= Word(1) << (i % 64);
		for (Word *p = row(0); p != row(n); ++p) *p = ~*p;
	}
	auto *available = row(n), *candidates = row(n + 1);
	std::vector<int> path, best, result;
	path.reserve(n), best.reserve(n);
	auto expand = [&] {
		std::copy_n(candidates, width, available);
		for (std::size_t j = 0; j < width; ++j) while (available[j]) {
			int v = int(64 * j + std::countr_zero(available[j]));
			best.push_back(v);
			for (std::size_t k = j; k < width; ++k) available[k] &= row(v)[k];
		}
		for (;;) {
			if (path.size() > best.size()) best = path;
			Word *branch = candidates + width;
			std::copy_n(candidates, width, branch);
			for (std::size_t color = path.size(); color < best.size(); ++color) {
				std::copy_n(branch, width, available);
				bool used = false;
				for (std::size_t j = 0; j < width; ++j) while (available[j]) {
					int b = std::countr_zero(available[j]);
					auto *neighbors = row(64 * j + b);
					used = true;
					available[j] &= available[j] - 1;
					branch[j] ^= Word(1) << b;
					for (std::size_t k = j; k < width; ++k) available[k] &= ~neighbors[k];
				}
				if (!used) break;
			}
			for (;;) {
				std::size_t j = 0;
				while (j < width && !branch[j]) ++j;
				if (j < width) {
					int b = std::countr_zero(branch[j]), v = int(64 * j + b);
					path.push_back(v);
					branch[j] &= branch[j] - 1;
					candidates[j] ^= Word(1) << b;
					auto *next = branch + width, *neighbors = row(v);
					for (std::size_t k = 0; k < width; ++k) next[k] = candidates[k] & neighbors[k];
					candidates = next;
					break;
				}
				if (path.empty()) return;
				path.pop_back();
				candidates -= 2 * width;
				branch -= 2 * width;
			}
		}
	};
	std::vector<Word> remaining(width, ~Word(0));
	remaining.back() >>= (64 - n % 64) % 64;
	if (independent) {
		std::copy_n(remaining.data(), width, candidates);
		expand();
		return best;
	}
	for (std::size_t j = 0; j < width; ++j) while (remaining[j]) {
		std::fill_n(candidates, width, Word(0));
		candidates[j] = remaining[j] & -remaining[j];
		remaining[j] &= remaining[j] - 1;
		path.push_back(int(64 * j + std::countr_zero(candidates[j])));
		for (std::size_t i = 0; i < path.size(); ++i) {
			const auto *neighbors = row(path[i]);
			for (std::size_t k = j; k < width; ++k) {
				Word next = remaining[k] & ~neighbors[k];
				remaining[k] &= neighbors[k];
				candidates[k] |= next;
				for (; next; next &= next - 1) path.push_back(int(64 * k + std::countr_zero(next)));
			}
		}
		path.clear();
		best.clear();
		expand();
		result.insert(result.end(), best.begin(), best.end());
	}
	return result;
}

inline std::vector<int> solve(int n, Edges edges, bool independent) {
	assert(0 <= n && n < std::numeric_limits<int>::max());
	assert(edges.size() <= std::size_t(std::numeric_limits<int>::max() / 2));
	if (n == 0) return {};
	if (edges.empty()) {
		if (!independent) return {0};
		std::vector<int> answer(n);
		for (int i = 0; i < n; ++i) answer[i] = i;
		return answer;
	}
	if (n <= 64) return search(n, independent, [&](auto add) {
		for (auto [u, v] : edges) {
			assert(0 <= u && u < n && 0 <= v && v < n && u != v);
			add(u, v), add(v, u);
		}
	});

	UndirectedVertexCSR g(n, edges);
	std::vector<int> index(n, -1), vertices, answer;
	for (int root = 0; root < n; ++root) if (index[root] == -1) {
		vertices.clear();
		vertices.push_back(root);
		index[root] = 0;
		for (std::size_t i = 0; i < vertices.size(); ++i) {
			int u = vertices[i];
			for (int v : g[u]) {
				assert(u != v);
				if (index[v] != -1) continue;
				index[v] = int(vertices.size());
				vertices.push_back(v);
			}
		}
		if (!independent && vertices.size() <= answer.size()) continue;
		if (vertices.size() == 1) {
			answer.push_back(root);
			continue;
		}
		auto local = search(int(vertices.size()), independent, [&](auto add) {
			for (int u : vertices) for (int v : g[u]) add(index[u], index[v]);
		});
		if (!independent) {
			if (local.size() <= answer.size()) continue;
			answer.clear();
		}
		for (int id : local) answer.push_back(vertices[id]);
	}
	std::fill(index.begin(), index.end(), 0);
	for (int v : answer) index[v] = 1;
	answer.clear();
	for (int v = 0; v < n; ++v) if (index[v]) answer.push_back(v);
	return answer;
}
}

#endif
