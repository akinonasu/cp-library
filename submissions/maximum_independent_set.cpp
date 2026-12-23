#line 1 "test/maximum_independent_set.test.cpp"
#define PROBLEM "https://judge.yosupo.jp/problem/maximum_independent_set"
#line 1 "graph/maximum_independent_set.hpp"



#line 1 "components/clique_search.hpp"



#line 1 "components/bipartite_matching_core.hpp"



#line 1 "components/default_init_allocator.hpp"



#include <memory>
#include <new>

template <class T>
struct DefaultInitAllocator : std::allocator<T> {
	template <class U>
	struct rebind {
		using other = DefaultInitAllocator<U>;
	};
	DefaultInitAllocator() = default;
	template <class U>
	DefaultInitAllocator(const DefaultInitAllocator<U> &) noexcept {}
	template <class U>
	void construct(U *p) { ::new (static_cast<void *>(p)) U; }
};


#line 5 "components/bipartite_matching_core.hpp"
#include <algorithm>
#line 1 "components/assert.hpp"



#include <cassert>
#ifndef assert
// oj-bundle may omit a repeated <cassert>.
#include <assert.h>
#endif


#line 7 "components/bipartite_matching_core.hpp"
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


#line 1 "components/undirected_csr.hpp"



#line 6 "components/undirected_csr.hpp"
#include <cstddef>
#line 10 "components/undirected_csr.hpp"
#include <type_traits>
#line 13 "components/undirected_csr.hpp"

namespace undirected_csr_detail {
template <bool Oriented = false, class Buffer>
int build(int n, std::span<const std::pair<int, int>> edges, std::vector<int>& start, Buffer& adj) {
	using Arc = std::remove_reference_t<decltype(adj[0])>;
	assert(0 <= n && n < std::numeric_limits<int>::max());
	assert(edges.size() <= std::size_t(std::numeric_limits<int>::max() / 2));
	start.assign(std::size_t(n) + 1, 0);
	for (auto [u, v] : edges) {
		assert(0 <= u && u < n && 0 <= v && v < n);
		++start[u], ++start[v];
	}
	int maximum = 0, end = 0;
	for (int v = 0; v < n; ++v) {
		if constexpr (Oriented) maximum = std::max(maximum, start[v]);
		end += start[v];
		start[v] = end;
	}
	start[n] = end;
	if constexpr (std::is_same_v<Buffer, std::vector<Arc>>) adj.resize(end);
	else adj.reset(new Arc[end]);
	for (int i = static_cast<int>(edges.size()); i-- > 0;) {
		auto [u, v] = edges[i];
		if constexpr (std::is_same_v<Arc, int>) {
			adj[--start[v]] = u;
			adj[--start[u]] = v;
		} else {
			adj[--start[v]] = {u, Oriented ? 2 * i + 1 : i};
			adj[--start[u]] = {v, Oriented ? 2 * i : i};
		}
	}
	return maximum;
}
}

struct UndirectedCSR {
	struct Arc { int to, id; };
	int n;
	std::vector<int> start;
	std::unique_ptr<Arc[]> adj;
	UndirectedCSR(int n, std::span<const std::pair<int, int>> edges) : n(n) {
		undirected_csr_detail::build(n, edges, start, adj);
	}
	std::span<const Arc> operator[](int v) const {
		assert(0 <= v && v < n);
		return {adj.get() + start[v], std::size_t(start[v + 1] - start[v])};
	}
};

struct UndirectedVertexCSR {
	int n;
	std::vector<int> start;
	std::unique_ptr<int[]> adj;
	UndirectedVertexCSR(int n, std::span<const std::pair<int, int>> edges) : n(n) {
		undirected_csr_detail::build(n, edges, start, adj);
	}
	std::span<const int> operator[](int v) const {
		assert(0 <= v && v < n);
		return {adj.get() + start[v], std::size_t(start[v + 1] - start[v])};
	}
};


#line 7 "components/clique_search.hpp"
#include <bit>
#line 14 "components/clique_search.hpp"
#include <stdexcept>
#line 17 "components/clique_search.hpp"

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


#line 8 "graph/maximum_independent_set.hpp"

[[nodiscard]] inline std::vector<int> maximum_independent_set(int n, std::span<const std::pair<int, int>> edges) {
	return clique_search_detail::solve(n, edges, true);
}


#line 1 "components/fast_io.hpp"



#line 5 "components/fast_io.hpp"
#include <array>
#line 8 "components/fast_io.hpp"
#include <charconv>
#line 11 "components/fast_io.hpp"
#include <cstdio>
#include <cstring>
#line 15 "components/fast_io.hpp"
#include <string>
#include <string_view>
#line 18 "components/fast_io.hpp"
#if defined(__unix__) || defined(__APPLE__)
#include <sys/mman.h>
#include <sys/stat.h>
#include <unistd.h>
#endif

namespace fast_io_detail { struct BulkInput; struct BulkOutput; }

class FastInput {
	using byte = unsigned char;
	friend struct fast_io_detail::BulkInput;
	static constexpr std::size_t cap = 1 << 16;
	FILE *file = nullptr;
	std::unique_ptr<char[]> buf;
	const char *current = "", *end = current;
	std::string scratch;
	char local[64];
	void *map = nullptr;
	std::size_t mapped = 0;
	bool refill() {
		if (!file) return false;
		auto n = std::fread(buf.get(), 1, cap, file);
		current = buf.get();
		end = current + n;
		return n;
	}
	bool skip() {
		do {
			while (current != end && byte(*current) <= ' ') ++current;
			if (current != end) return true;
		} while (refill());
		return false;
	}
	static const char *scan(const char *p, const char *end) {
		while (end - p >= 8) {
			std::uint64_t x;
			std::memcpy(&x, p, 8);
			const auto mask = (x - 0x2121212121212121ULL) & ~x & 0x8080808080808080ULL;
			if (mask) {
				if constexpr (std::endian::native == std::endian::little) return p + std::countr_zero(mask) / 8;
				break;
			}
			p += 8;
		}
		while (p != end && byte(*p) > ' ') ++p;
		return p;
	}
public:
	explicit FastInput(FILE *input = stdin) {
#if defined(__unix__) || defined(__APPLE__)
		struct stat st;
		int fd = fileno(input);
		auto offset = ftello(input);
		if (fd >= 0 && offset >= 0 && !fstat(fd, &st) && S_ISREG(st.st_mode) && st.st_size > offset) {
			auto n = st.st_size - offset;
			if (n <= 16384) {
				if (n > off_t(sizeof local)) buf.reset(new char[n]);
				char *p = buf ? buf.get() : local;
				if (pread(fd, p, n, offset) == n) {
					current = p;
					end = p + n;
					return;
				}
			}
			mapped = st.st_size;
			map = mmap(nullptr, mapped, PROT_READ, MAP_PRIVATE, fd, 0);
			if (map != MAP_FAILED) {
				current = static_cast<const char *>(map) + offset;
				end = current + n;
				return;
			}
			map = nullptr;
		}
#endif
		file = input;
		buf.reset(new char[cap]);
	}
	explicit FastInput(std::string_view input) : current(input.empty() ? "" : input.data()), end(current + input.size()) {}
	FastInput(const FastInput &) = delete;
	FastInput &operator=(const FastInput &) = delete;
	~FastInput() {
#if defined(__unix__) || defined(__APPLE__)
		if (map) munmap(map, mapped);
#endif
	}
	std::string_view token() {
		if (!skip()) return {};
		const char *begin = current;
		current = scan(current, end);
		if (current != end || !file) return {begin, std::size_t(current - begin)};
		scratch.assign(begin, end);
		while (refill()) {
			current = scan(current, end);
			scratch.append(buf.get(), current - buf.get());
			if (current != end) break;
		}
		return scratch;
	}
	template <class T>
	bool read(T &value) {
		if constexpr (std::is_integral_v<T> && !std::is_same_v<T, bool>) {
			if (!skip()) return false;
			if constexpr (std::is_unsigned_v<T> && sizeof(T) == 4 && std::endian::native == std::endian::little) {
				if (end - current >= 11) {
					std::uint64_t x;
					std::memcpy(&x, current, 8);
					if (!(((x + 0x4646464646464646ULL) | (x - 0x3030303030303030ULL)) & 0x8080808080808080ULL)) {
						x &= 0x0f0f0f0f0f0f0f0fULL;
						x = (x * 10 + (x >> 8)) & 0x00ff00ff00ff00ffULL;
						x = (x * 100 + (x >> 16)) & 0x0000ffff0000ffffULL;
						std::uint64_t v = std::uint32_t(x * 10000 + (x >> 32));
						int n = 8;
						for (; n < 10 && byte(current[n]) - unsigned('0') < 10; ++n)
							v = v * 10 + (current[n] - '0');
						if (byte(current[n]) <= ' ' && v <= 0xffffffffULL) {
							current += n;
							value = T(v);
							return true;
						}
					}
				}
			}
			T v{};
			auto result = std::from_chars(current, end, v);
			if (result.ec == std::errc{} && (result.ptr != end ? byte(*result.ptr) <= ' ' : !file)) {
				current = result.ptr;
				value = v;
				return true;
			}
		}
		auto s = token();
		if (s.empty()) return false;
		if constexpr (std::is_same_v<T, bool>) {
			assert(s == "0" || s == "1");
			value = s[0] == '1';
		} else if constexpr (std::is_integral_v<T>) {
			auto result = std::from_chars(s.data(), s.data() + s.size(), value);
			assert(result.ec == std::errc{} && result.ptr == s.data() + s.size());
			(void)result;
		} else value = T(s);
		return true;
	}
};

class FastOutput {
	friend struct fast_io_detail::BulkOutput;
	inline static constexpr auto quads = [] {
		std::array<std::array<char, 4>, 10000> table{};
		for (int i = 0; i < 10000; ++i)
			table[i] = {char('0' + i / 1000), char('0' + i / 100 % 10), char('0' + i / 10 % 10), char('0' + i % 10)};
		return table;
	}();
	FILE *file;
	char local[128], *data = local;
	std::unique_ptr<char[]> heap;
	std::size_t cap = sizeof local, length = 0;
	char *reserve(std::size_t n) {
		if (n > cap - length) [[unlikely]] {
			if ((heap || n > 65536 - length) && !flush()) throw std::runtime_error("output failed");
			if (!heap || n > cap) {
				auto size = std::max(n, heap ? 2 * cap : std::size_t(65536) << (n > 65536));
				heap.reset(new char[size]);
				cap = size;
				if (length) std::memcpy(heap.get(), local, length);
				data = heap.get();
			}
		}
		return data + length;
	}

public:
	explicit FastOutput(FILE *output = stdout) : file(output) {}
	FastOutput(const FastOutput &) = delete;
	FastOutput &operator=(const FastOutput &) = delete;
	~FastOutput() { flush(); }
	bool flush() {
		std::size_t offset = 0;
		while (offset < length) {
			auto n = std::fwrite(data + offset, 1, length - offset, file);
			if (!n) {
				std::memmove(data, data + offset, length - offset);
				length -= offset;
				return false;
			}
			offset += n;
		}
		length = 0;
		return std::fflush(file) == 0;
	}
	void write(char c) { *reserve(1) = c; ++length; }
	void write(__uint128_t value) {
		if (value <= UINT64_MAX) return write(std::uint64_t(value));
		write(value / 10000);
		write(std::string_view(quads[value % 10000].data(), 4));
	}
	void write(__int128_t value) {
		__uint128_t mag = __uint128_t(value);
		if (value < 0) write('-'), mag = 0 - mag;
		write(mag);
	}
	void write(std::string_view s) {
		char *out = reserve(s.size());
		if (!s.empty()) std::memcpy(out, s.data(), s.size());
		length += s.size();
	}
	template <class T> requires std::is_integral_v<T>
	void write(T value) {
		char *out = reserve(32);
		if constexpr (std::is_same_v<T, bool>) *out = '0' + value, ++length;
		else if constexpr (std::is_unsigned_v<T> && sizeof(T) == 4) {
			char *p = out;
			if (value >= 100000000) {
				auto high = value / 100000000, low = value % 100000000;
				p = std::to_chars(p, p + 2, high).ptr;
				std::memcpy(p, quads[low / 10000].data(), 4);
				std::memcpy(p + 4, quads[low % 10000].data(), 4);
				p += 8;
			} else if (value >= 10000) {
				p = std::to_chars(p, p + 4, value / 10000).ptr;
				std::memcpy(p, quads[value % 10000].data(), 4);
				p += 4;
			} else p = std::to_chars(p, p + 4, value).ptr;
			length += p - out;
		} else length += std::to_chars(out, out + 32, value).ptr - out;
	}
	template <class T> requires requires(const T &value, char *out) { value.decimal_capacity(); value.to_chars(out); }
	void write(const T &value) {
		char *out = reserve(value.decimal_capacity());
		length += value.to_chars(out) - out;
	}
	template <class T>
	void println(const T &value) { write(value); write('\n'); }
};


#line 6 "test/maximum_independent_set.test.cpp"

int main() {
	FastInput input;
	FastOutput output;
	int n = 0, m = 0;
	input.read(n), input.read(m);
	std::vector<std::pair<int, int>> edges(m);
	for (auto &[u, v] : edges) input.read(u), input.read(v);
	auto answer = maximum_independent_set(n, edges);
	output.println(answer.size());
	for (int v : answer) output.write(v), output.write(' ');
	output.write('\n');
}
