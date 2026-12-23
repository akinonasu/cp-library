#ifndef CP_LIBRARY_CLIQUE_SEARCH_HPP
#define CP_LIBRARY_CLIQUE_SEARCH_HPP

#include "bipartite_matching_core.hpp"
#include "undirected_csr.hpp"
#include <algorithm>
#include <bit>
#include "assert.hpp"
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

inline void bipartite(const UndirectedVertexCSR& g, std::vector<int>& vertices,
		const std::vector<unsigned char>& color, std::vector<int>& index, std::vector<int>& answer) {
	auto middle = std::partition(vertices.begin(), vertices.end(), [&](int v) { return color[v] == 1; });
	const int n = int(vertices.size()), first = int(middle - vertices.begin());
	const int l = std::min(first, n - first), r = n - l;
	const int *a = vertices.data(), *b = a + first;
	if (first > l) std::swap(a, b);
	for (int v = 0; v < r; ++v) index[b[v]] = v;
	std::vector<int> left(l, -1), right(r, -1);
	int matched = 0;
	for (int u = 0; u < l; ++u) for (int x : g[a[u]]) {
		int v = index[x];
		if (right[v] >= 0) continue;
		left[u] = v, right[v] = u, ++matched;
		break;
	}
	if (matched < l) {
		bipartite_matching_detail::CSR graph(l, {}, false);
		std::vector<int> stamp(r, -1);
		for (int u = 0; u < l; ++u) {
			for (int x : g[a[u]]) {
				int v = index[x];
				if (stamp[v] != u) stamp[v] = u, graph.adj.push_back(v);
			}
			graph.start[u + 1] = int(graph.adj.size());
		}
		matched += bipartite_matching_detail::augment(graph, left, right);
	}
	if (matched == l) {
		answer.insert(answer.end(), b, b + r);
		return;
	}
	std::vector<int> queue;
	for (int u = 0; u < l; ++u) if (left[u] < 0) queue.push_back(u);
	for (std::size_t i = 0; i < queue.size(); ++i) {
		int x = a[queue[i]];
		answer.push_back(x);
		for (int y : g[x]) {
			int& u = right[index[y]];
			if (u >= 0) queue.push_back(u), u = -2;
		}
	}
	for (int v = 0; v < r; ++v) if (right[v] != -2) answer.push_back(b[v]);
}

inline std::vector<int> independent_set(const UndirectedVertexCSR& g) {
	std::vector<unsigned char> color(g.n);
	std::vector<int> index(g.n), vertices, answer;
	for (int root = 0; root < g.n; ++root) if (!color[root]) {
		if (g[root].empty()) {
			answer.push_back(root);
			continue;
		}
		vertices.clear();
		vertices.push_back(root);
		color[root] = 1;
		int degree_sum = 0;
		bool two_colors = true;
		for (std::size_t i = 0; i < vertices.size(); ++i) {
			int u = vertices[i];
			index[u] = int(i);
			degree_sum += int(g[u].size());
			for (int v : g[u]) {
				assert(u != v);
				if (!color[v]) {
					color[v] = 3 - color[u];
					vertices.push_back(v);
				} else if (color[v] == color[u]) two_colors = false;
			}
		}
		if (degree_sum / 2 == int(vertices.size()) - 1) {
			for (auto it = vertices.rbegin(); it != vertices.rend(); ++it) {
				int u = *it;
				if (color[u] == 3) continue;
				answer.push_back(u);
				for (int v : g[u]) color[v] = 3;
			}
		} else if (two_colors && vertices.size() > 16) {
			bipartite(g, vertices, color, index, answer);
		} else {
			auto local = search(int(vertices.size()), true, [&](auto add) {
				for (int u : vertices) for (int v : g[u]) add(index[u], index[v]);
			});
			for (int id : local) answer.push_back(vertices[id]);
		}
	}
	std::fill(color.begin(), color.end(), 0);
	for (int v : answer) color[v] = 1;
	answer.clear();
	for (int v = 0; v < g.n; ++v) if (color[v]) answer.push_back(v);
	return answer;
}

inline std::vector<int> clique(const UndirectedVertexCSR& g) {
	struct Frame { int u, next, low; bool odd; };
	std::vector<Frame> stack;
	std::vector<int> depth(g.n, -1), index(g.n, -1), active, answer;
	auto visit = [&](int v) {
		depth[v] = int(stack.size());
		index[v] = int(active.size());
		active.push_back(v);
		stack.push_back({v, g.start[v], depth[v], false});
	};
	for (int root = 0; root < g.n; ++root) if (depth[root] < 0 && !g[root].empty()) {
		visit(root);
		while (!stack.empty()) {
			auto& [u, next, low, odd] = stack.back();
			if (next < g.start[u + 1]) {
				int v = g.adj[next++];
				assert(u != v);
				if (depth[v] < 0) visit(v);
				else if (depth[v] < depth[u]) {
					low = std::min(low, depth[v]);
					odd |= (depth[u] - depth[v]) % 2 == 0;
				}
				continue;
			}
			const int start = index[u], minimum = low;
			const bool has_odd_cycle = odd;
			stack.pop_back();
			if (stack.empty()) break;
			auto& parent = stack.back();
			parent.low = std::min(parent.low, minimum);
			const int p = parent.u;
			if (minimum < depth[p]) {
				parent.odd |= has_odd_cycle;
				continue;
			}
			const int count = int(active.size()) - start + 1;
			if (!has_odd_cycle) {
				if (answer.empty()) answer = {p, active[start]};
			} else if (count > int(answer.size())) {
				auto local = search(count, false, [&](auto add) {
					for (int i = 1; i < count; ++i) for (int v : g[active[start + i - 1]]) {
						if (v == p) add(i, 0), add(0, i);
						else if (index[v] >= start) add(i, index[v] - start + 1);
					}
				});
				if (local.size() > answer.size()) {
					answer.clear();
					for (int id : local) answer.push_back(id ? active[start + id - 1] : p);
				}
			}
			while (int(active.size()) > start) {
				index[active.back()] = -1;
				active.pop_back();
			}
		}
		active.clear();
	}
	std::sort(answer.begin(), answer.end());
	return answer;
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
	return independent ? independent_set(g) : clique(g);
}
}

#endif
