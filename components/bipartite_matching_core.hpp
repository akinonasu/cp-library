#ifndef BIPARTITE_MATCHING_CORE_HPP
#define BIPARTITE_MATCHING_CORE_HPP

#include "default_init_allocator.hpp"
#include <algorithm>
#include "assert.hpp"
#include <cstdint>
#include <limits>
#include <numeric>
#include <optional>
#include <span>
#include <utility>
#include <vector>

namespace bipartite_matching_detail {
struct CSR {
	std::vector<int> start, adj;
	CSR(int n, std::span<const std::pair<int, int>> edges, bool transpose) : start(n + 1), adj(edges.size()) {
		for (auto [u, v] : edges) ++start[transpose ? v : u];
		std::partial_sum(start.begin(), start.end(), start.begin());
		for (auto it = edges.rbegin(); it != edges.rend(); ++it) {
			auto [u, v] = *it;
			adj[--start[transpose ? v : u]] = transpose ? u : v;
		}
	}
	CSR(int n, const CSR& graph) : start(n + 1), adj(graph.adj.size()) {
		for (int v : graph.adj) ++start[v];
		std::partial_sum(start.begin(), start.end(), start.begin());
		for (int u = int(graph.start.size()) - 2; u >= 0; --u)
			for (int e = graph.start[u + 1]; e > graph.start[u];) adj[--start[graph.adj[--e]]] = u;
	}
};

struct Result { int added; bool maximum; };

inline Result hopcroft_karp(const CSR& graph, std::vector<int>& left, std::vector<int>& right,
	int phases = std::numeric_limits<int>::max(), int max_distance = std::numeric_limits<int>::max()) {
	int n = int(left.size()), added = 0;
	const int active = std::min(n, int(graph.adj.size()));
	int roots = 0;
	std::vector<int, DefaultInitAllocator<int>> distance(n), queue(active), next(n), path(active);
	std::fill(distance.begin(), distance.end(), -1);
	for (int u = 0; u < n; ++u)
		if (left[u] < 0 && graph.start[u] != graph.start[u + 1]) queue[roots++] = u;
	for (int phase = 0; phase < phases; ++phase) {
		int tail = roots, limit = n + 1;
		for (int i = 0; i < roots; ++i) distance[queue[i]] = 0;
		for (int head = 0; head < tail; ++head) {
			int u = queue[head];
			if (distance[u] >= limit) break;
			next[u] = graph.start[u];
			for (int e = graph.start[u]; e < graph.start[u + 1]; ++e) {
				int w = right[graph.adj[e]];
				if (w < 0) limit = distance[u] + 1;
				else if (distance[w] < 0) distance[w] = distance[u] + 1, queue[tail++] = w;
			}
		}
		if (limit == n + 1) return {added, true};
		if (limit > max_distance) return {added, false};
		int remaining = 0;
		for (int i = 0; i < roots; ++i) {
			int depth = 1, root = queue[i];
			path[0] = root;
			while (depth) {
				int u = path[depth - 1];
				bool descend = false, found = false;
				while (next[u] < graph.start[u + 1]) {
					int v = graph.adj[next[u]++], w = right[v];
					if (w < 0) {
						if (distance[u] + 1 != limit) continue;
						while (depth) {
							int x = path[--depth], previous = left[x];
							left[x] = v, right[v] = x;
							distance[x] = -1;
							v = previous;
						}
						++added;
						found = true;
						break;
					}
					if (distance[w] == distance[u] + 1 && distance[w] < limit) {
						path[depth++] = w;
						descend = true;
						break;
					}
				}
				if (found) break;
				if (!descend) distance[u] = -1, --depth;
			}
			if (left[root] < 0) queue[remaining++] = root;
		}
		if (!remaining) return {added, true};
		for (int i = roots; i < tail; ++i) distance[queue[i]] = -1;
		roots = remaining;
	}
	return {added, false};
}

inline int degree_greedy(const CSR& graph, const CSR& reverse, std::vector<int>& left, std::vector<int>& right,
	std::vector<int>& dl, std::vector<int>& dr, std::vector<int>& queue) {
	int l = int(left.size()), r = int(right.size()), added = 0;
	int tail = 0;
	for (int u = 0; u < l; ++u) {
		dl[u] = graph.start[u + 1] - graph.start[u];
		if (dl[u] == 1) queue[tail++] = u;
	}
	for (int v = 0; v < r; ++v) {
		dr[v] = reverse.start[v + 1] - reverse.start[v];
		if (dr[v] == 1) queue[tail++] = l + v;
	}
	int head = 0, cursor = 0;
	for (;;) {
		int u = -1, v = -1;
		while (head < tail) {
			int x = queue[head++];
			if (x < l) {
				if (!dl[x]) continue;
				u = x;
				break;
			} else {
				x -= l;
				if (!dr[x]) continue;
				v = x;
				break;
			}
		}
		if (u < 0 && v < 0) {
			while (cursor < l && !dl[cursor]) ++cursor;
			if (cursor == l) break;
			u = cursor;
			v = left[u];
		}
		if (v < 0) {
			for (int e = graph.start[u]; e < graph.start[u + 1]; ++e) if (dr[graph.adj[e]]) {
				v = graph.adj[e];
				break;
			}
		}
		if (u < 0) {
			for (int e = reverse.start[v]; e < reverse.start[v + 1]; ++e) if (dl[reverse.adj[e]]) {
				u = reverse.adj[e];
				break;
			}
		}
		if (left[u] != v) {
			int previous = right[v];
			assert(left[u] < 0 || previous < 0);
			if (left[u] >= 0) right[left[u]] = -1;
			else if (previous >= 0) left[previous] = -1;
			else ++added;
			left[u] = v, right[v] = u;
		}
		dl[u] = dr[v] = 0;
		for (int e = graph.start[u]; e < graph.start[u + 1]; ++e) {
			int x = graph.adj[e];
			if (dr[x] && --dr[x] == 1) queue[tail++] = l + x;
		}
		for (int e = reverse.start[v]; e < reverse.start[v + 1]; ++e) {
			int x = reverse.adj[e];
			if (dl[x] && --dl[x] == 1) queue[tail++] = x;
		}
	}
	return added;
}

inline int warm_start(const CSR& graph, const CSR& reverse, std::vector<int>& left, std::vector<int>& right,
	int multiplier, int deficit) {
	int l = int(left.size()), r = int(right.size()), n = l + r, added = 0;
	std::vector<int> dl(l), dr(r), queue(n);
	added = degree_greedy(graph, reverse, left, right, dl, dr, queue);
	if (added == deficit) return added;
	std::span<int> bfs(queue.data(), l), active(queue.data() + l, r);
	std::uint64_t work = 0, budget = std::uint64_t(graph.adj.size() + n) * multiplier;
	int head = 0, tail = 0, count = 0, steps = 0;
	bool first = true;
	for (;;) {
		if (!steps) {
			work += n;
			if (work > budget) return added;
			int end = 0;
			std::fill(dr.begin(), dr.end(), n);
			for (int u = 0; u < l; ++u) {
				dl[u] = left[u] < 0 ? 0 : n;
				if (left[u] < 0) bfs[end++] = u;
			}
			for (int begin = 0; begin < end; ++begin) {
				int u = bfs[begin];
				work += graph.start[u + 1] - graph.start[u];
				if (work > budget) return added;
				for (int e = graph.start[u]; e < graph.start[u + 1]; ++e) {
					int v = graph.adj[e];
					if (dr[v] <= dl[u] + 1) continue;
					dr[v] = dl[u] + 1;
					int w = right[v];
					if (w >= 0 && dl[w] == n) dl[w] = dr[v] + 1, bfs[end++] = w;
				}
			}
			if (first) {
				for (int v = 0; v < r; ++v) if (right[v] < 0 && dr[v] < n) active[count++] = v;
				tail = count == r ? 0 : count;
				first = false;
			}
		}
		if (!count) return added;
		int v = active[head++], best = -1, minimum = n;
		if (head == r) head = 0;
		--count;
		work += reverse.start[v + 1] - reverse.start[v] + 1;
		if (work > budget) return added;
		for (int e = reverse.start[v]; e < reverse.start[v + 1]; ++e) {
			int u = reverse.adj[e];
			if (dl[u] < minimum) minimum = dl[u], best = u;
		}
		if (best >= 0) {
			int previous = left[best];
			if (previous < 0) ++added;
			else {
				right[previous] = -1;
				active[tail++] = previous;
				if (tail == r) tail = 0;
				++count;
			}
			left[best] = v, right[v] = best;
			dl[best] += 2;
			if (added == deficit) return added;
		}
		if (++steps == n) steps = 0;
	}
}

inline int warm_start(const CSR& graph, std::vector<int>& left, std::vector<int>& right, int multiplier) {
	assert(multiplier >= 0);
	int r = int(right.size());
	int deficit = int(std::count(left.begin(), left.end(), -1));
	if (!deficit || !multiplier) return 0;
	CSR reverse(r, graph);
	return warm_start(graph, reverse, left, right, multiplier, deficit);
}

inline int contract(const CSR& graph, const CSR& reverse, std::vector<int>& left, std::vector<int>& right,
	int active, int bound, int multiplier) {
	int l = int(left.size()), r = int(right.size());
	std::vector<int> comp(l, -1), parent(l, -1), order, index(r, -1);
	order.reserve(active);
	int n = 0;
	for (int u = 0; u < l; ++u) {
		if (comp[u] >= 0 || graph.start[u] == graph.start[u + 1]) continue;
		comp[u] = n++;
		int head = int(order.size());
		order.push_back(u);
		for (; head < int(order.size()); ++head) {
			int x = order[head];
			for (int e = graph.start[x]; e < graph.start[x + 1]; ++e) {
				int v = graph.adj[e], at = reverse.start[v];
				if (reverse.start[v + 1] - at != 2) continue;
				int y = x ^ reverse.adj[at] ^ reverse.adj[at + 1];
				if (comp[y] >= 0) continue;
				comp[y] = comp[x];
				index[v] = -2;
				parent[y] = v;
				order.push_back(y);
			}
		}
	}
	if (8LL * (active - n) < active) return -1;
	int count = active - n;
	CSR reduced(n, {}, false);
	reduced.adj.reserve(graph.adj.size() - 2 * count);
	std::vector<int> b;
	auto &a = left;
	a.assign(n, -1);
	b.reserve(std::min<std::size_t>(r, graph.adj.size() - 2 * count));
	for (int u : order) {
		int x = comp[u];
		for (int e = graph.start[u]; e < graph.start[u + 1]; ++e) {
			int v = graph.adj[e], &y = index[v];
			if (y == -2) continue;
			if (y == -1) {
				y = int(b.size());
				right[y] = v;
				b.push_back(-1);
			}
			reduced.adj.push_back(y);
			if (a[x] < 0 && b[y] < 0) a[x] = y, b[y] = x, ++count;
		}
		reduced.start[x + 1] = int(reduced.adj.size());
	}
	if (count < bound) count += warm_start(reduced, a, b, multiplier);
	if (count < bound) count += hopcroft_karp(reduced, a, b).added;
	for (int x = 0; x < n; ++x) order[x] = a[x] < 0 ? -1 : right[a[x]];
	left.assign(l, -1);
	std::fill(right.begin(), right.end(), -1);
	for (int x = 0; x < n; ++x) {
		if (order[x] < 0) continue;
		int v = order[x], e = reverse.start[v];
		while (comp[reverse.adj[e]] != x) ++e;
		int u = reverse.adj[e];
		for (;;) {
			left[u] = v, right[v] = u;
			v = parent[u];
			if (v < 0) break;
			int at = reverse.start[v];
			u ^= reverse.adj[at] ^ reverse.adj[at + 1];
		}
	}
	for (int u = 0; u < l; ++u) if (left[u] < 0 && parent[u] >= 0) left[u] = parent[u], right[parent[u]] = u;
	return count;
}

struct Degrees {
	int active = 0, twos = 0;
	bool leaf = false;
	explicit Degrees(const CSR& g) {
		for (std::size_t i = 1; i < g.start.size(); ++i) {
			int degree = g.start[i] - g.start[i - 1];
			active += degree > 0;
			twos += degree == 2;
			leaf |= degree == 1;
		}
	}
};

inline int augment(const CSR& graph, std::vector<int>& left, std::vector<int>& right,
	int multiplier = 16, int root_divisor = 32, int easy_phases = 8) {
	assert(multiplier >= 0);
	int roots = 0, n = int(left.size());
	for (int u = 0; u < n; ++u) roots += left[u] < 0 && graph.start[u] != graph.start[u + 1];
	if (!roots) return 0;
	Result initial{0, false};
	if (root_divisor > 0 && roots <= std::max(64, n / root_divisor)) initial = hopcroft_karp(graph, left, right, easy_phases);
	if (initial.maximum || initial.added == roots) return initial.added;
	if (!multiplier) return initial.added + hopcroft_karp(graph, left, right).added;
	CSR reverse(int(right.size()), graph);
	const Degrees a(graph), b(reverse);
	int bound = std::min(a.active, b.active);
	int before = a.active - roots, deficit = bound - before - initial.added;
	if (!deficit) return initial.added;
	if (deficit > 64 && !a.leaf && !b.leaf && std::min(a.twos, b.twos) < bound &&
		(4LL * a.twos >= a.active || 4LL * b.twos >= b.active)) {
		int count = a.twos > b.twos ? contract(reverse, graph, right, left, b.active, bound, multiplier)
			: contract(graph, reverse, left, right, a.active, bound, multiplier);
		if (count >= 0) return count - before;
	}
	int added = warm_start(graph, reverse, left, right, multiplier, deficit);
	if (added < deficit) added += hopcroft_karp(graph, left, right).added;
	return initial.added + added;
}

inline bool cover_side(std::span<const std::pair<int, int>> edges, bool transpose,
	const std::vector<int>& index, std::vector<int>& left, std::vector<int>& right) {
	int matched = int(left.size()) - int(std::count(left.begin(), left.end(), -1));
	CSR graph(int(left.size()), std::span<const std::pair<int, int>>{}, false);
	for (auto [u, v] : edges) {
		if (transpose) std::swap(u, v);
		int i = index[u];
		if (i < 0) continue;
		++graph.start[i + 1];
		if (left[i] < 0 && right[v] < 0) left[i] = v, right[v] = i, ++matched;
	}
	if (matched == int(left.size())) return true;
	for (int i = 0; i < int(left.size()); ++i) if (!graph.start[i + 1]) return false;
	std::partial_sum(graph.start.begin(), graph.start.end(), graph.start.begin());
	graph.adj.resize(graph.start.back());
	auto next = graph.start;
	for (auto [u, v] : edges) {
		if (transpose) std::swap(u, v);
		if (index[u] >= 0) graph.adj[next[index[u]]++] = v;
	}
	return matched + augment(graph, left, right) == int(left.size());
}

inline std::optional<std::vector<std::pair<int, int>>> matching_covering(int l, int r,
	std::span<const std::pair<int, int>> edges, std::span<const int> required_left,
	std::span<const int> required_right) {
	if (required_left.empty() && required_right.empty()) return std::vector<std::pair<int, int>>{};
	std::vector<int> index_left(l, -1), index_right(r, -1), selected_left, selected_right;
	for (int u : required_left) { assert(0 <= u && u < l); index_left[u] = 0; }
	for (int v : required_right) { assert(0 <= v && v < r); index_right[v] = 0; }
	for (int u = 0; u < l; ++u) if (index_left[u] >= 0) {
		index_left[u] = int(selected_left.size());
		selected_left.push_back(u);
	}
	for (int v = 0; v < r; ++v) if (index_right[v] >= 0) {
		index_right[v] = int(selected_right.size());
		selected_right.push_back(v);
	}
	if (selected_left.size() > std::size_t(r) || selected_right.size() > std::size_t(l)) return std::nullopt;
	bool transpose = selected_left.size() < selected_right.size();
	int first_size = transpose ? r : l, second_size = transpose ? l : r;
	const auto& first = transpose ? selected_right : selected_left;
	const auto& second = transpose ? selected_left : selected_right;
	const auto& first_index = transpose ? index_right : index_left;
	const auto& second_index = transpose ? index_left : index_right;
	std::vector<int> phase_left(first.size(), -1), mate_first(first_size, -1), mate_second(second_size, -1);
	if (!cover_side(edges, transpose, first_index, phase_left, mate_second)) return std::nullopt;
	for (int i = 0; i < int(first.size()); ++i) mate_first[first[i]] = phase_left[i];
	for (int& u : mate_second) if (u >= 0) u = first[u];
	bool covered = true;
	for (int v : second) covered = covered && mate_second[v] >= 0;
	if (!covered) {
		phase_left.assign(second.size(), -1);
		std::vector<int> phase_right(first_size, -1);
		for (int i = 0; i < int(second.size()); ++i) if (mate_second[second[i]] >= 0) {
			phase_left[i] = mate_second[second[i]];
			phase_right[phase_left[i]] = i;
		}
		if (!cover_side(edges, !transpose, second_index, phase_left, phase_right)) return std::nullopt;
		for (int root : second) if (mate_second[root] < 0) {
			int v = root;
			while (v >= 0 && second_index[v] >= 0) {
				int u = phase_left[second_index[v]], previous = mate_first[u];
				mate_first[u] = v, mate_second[v] = u;
				if (previous >= 0) mate_second[previous] = -1;
				v = previous;
			}
		}
	}
	const auto& left = transpose ? mate_second : mate_first;
	std::vector<std::pair<int, int>> result;
	result.reserve(std::min(std::size_t(std::min(l, r)), first.size() + second.size()));
	for (int u = 0; u < l; ++u) if (left[u] >= 0) result.emplace_back(u, left[u]);
	return result;
}

struct Analysis {
	int left_size;
	std::vector<int> start, adj, reverse_start, reverse_adj, component, matched_edge;
	std::vector<unsigned char> from_left, to_right;
	Analysis(int l, int r, std::span<const std::pair<int, int>> edges,
		const std::vector<int>& left, const std::vector<int>& right)
		: left_size(l), start(l + r + 1), adj(edges.size()), reverse_start(l + r + 1),
		  reverse_adj(edges.size()), matched_edge(l, -1), from_left(l + r), to_right(l + r) {
		for (int i = 0; i < int(edges.size()); ++i) {
			auto [u, v] = edges[i];
			if (left[u] == v && matched_edge[u] < 0) matched_edge[u] = i;
			v += l;
			if (matched_edge[u] == i) std::swap(u, v);
			++start[u + 1], ++reverse_start[v + 1];
		}
		std::partial_sum(start.begin(), start.end(), start.begin());
		std::partial_sum(reverse_start.begin(), reverse_start.end(), reverse_start.begin());
		auto next = start, reverse_next = reverse_start;
		for (int i = 0; i < int(edges.size()); ++i) {
			auto [u, v] = edges[i];
			v += l;
			if (matched_edge[u] == i) std::swap(u, v);
			adj[next[u]++] = v, reverse_adj[reverse_next[v]++] = u;
		}
		std::vector<int> queue(l + r);
		int tail = 0;
		for (int u = 0; u < l; ++u) if (left[u] < 0) queue[tail++] = u, from_left[u] = 1;
		reach(queue, tail, start, adj, from_left);
		tail = 0;
		for (int v = 0; v < r; ++v) if (right[v] < 0) queue[tail++] = l + v, to_right[l + v] = 1;
		reach(queue, tail, reverse_start, reverse_adj, to_right);
	}
	static void reach(std::vector<int>& queue, int tail, const std::vector<int>& start,
		const std::vector<int>& adj, std::vector<unsigned char>& seen) {
		for (int head = 0; head < tail; ++head) {
			int u = queue[head];
			for (int e = start[u]; e < start[u + 1]; ++e) if (!seen[adj[e]]) {
				int v = adj[e];
				seen[v] = 1, queue[tail++] = v;
			}
		}
	}
	void components() {
		int n = int(from_left.size());
		if (!component.empty() || !n) return;
		std::vector<unsigned char> seen(n);
		std::vector<int> order, stack, next = start;
		order.reserve(n), stack.reserve(n);
		for (int root = 0; root < n; ++root) if (!seen[root]) {
			seen[root] = 1;
			stack.push_back(root);
			while (!stack.empty()) {
				int u = stack.back();
				if (next[u] == start[u + 1]) order.push_back(u), stack.pop_back();
				else {
					int v = adj[next[u]++];
					if (!seen[v]) seen[v] = 1, stack.push_back(v);
				}
			}
		}
		component.assign(n, -1);
		int count = 0;
		for (auto it = order.rbegin(); it != order.rend(); ++it) if (component[*it] < 0) {
			component[*it] = count;
			stack.push_back(*it);
			while (!stack.empty()) {
				int u = stack.back();
				stack.pop_back();
				for (int e = reverse_start[u]; e < reverse_start[u + 1]; ++e) {
					int v = reverse_adj[e];
					if (component[v] < 0) component[v] = count, stack.push_back(v);
				}
			}
			++count;
		}
	}
};
}

#endif
