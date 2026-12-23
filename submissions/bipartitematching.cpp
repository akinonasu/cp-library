#line 1 "test/bipartite_matching.test.cpp"
#define PROBLEM "https://judge.yosupo.jp/problem/bipartitematching"
#line 1 "graph/bipartite_matching.hpp"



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


#line 1 "components/radix_sort.hpp"



#line 5 "components/radix_sort.hpp"
#include <array>
#include <cstddef>
#line 8 "components/radix_sort.hpp"
#include <type_traits>
#line 11 "components/radix_sort.hpp"

template <int Bits, class T, class Key>
void stable_radix_sort(std::vector<T> &values, Key &&key) {
	static_assert(1 <= Bits && Bits <= 16);
	constexpr unsigned buckets = 1U << Bits, mask = buckets - 1;
	using K = std::remove_cvref_t<decltype(key(std::declval<const T &>()))>;
	static_assert(std::is_integral_v<K> && std::is_unsigned_v<K> && sizeof(K) <= sizeof(std::uint64_t));
	if (values.size() < 2) return;
	if (values.size() < 256) {
		std::stable_sort(values.begin(), values.end(), [&](const T &a, const T &b) { return key(a) < key(b); });
		return;
	}
	std::uint64_t first = key(values.front()), previous = first, varying = 0;
	bool sorted = true;
	for (std::size_t i = 1; i < values.size(); ++i) {
		std::uint64_t current = key(values[i]);
		varying |= first ^ current;
		sorted &= previous <= current;
		previous = current;
	}
	if (sorted) return;
	std::vector<T> scratch(values.size());
	if constexpr (Bits == 11 && sizeof(K) <= 4) {
		if (values.size() <= UINT32_MAX && (varying & mask) && ((varying >> 11) & mask) && (varying >> 22)) {
			std::array<std::array<std::uint32_t, buckets>, 3> counts{};
			for (const auto &value : values) {
				std::uint32_t k = key(value);
				++counts[0][k & mask];
				++counts[1][(k >> 11) & mask];
				++counts[2][k >> 22];
			}
			for (int pass = 0; pass < 3; ++pass) {
				auto &count = counts[pass];
				std::uint32_t sum = 0;
				for (auto &x : count) {
					auto n = x;
					x = sum, sum += n;
				}
				for (auto &&value : values) scratch[count[(std::uint32_t(key(value)) >> (11 * pass)) & mask]++] = std::move(value);
				values.swap(scratch);
			}
			return;
		}
	}
	using Counts = std::conditional_t<(Bits <= 11), std::array<std::size_t, buckets>, std::vector<std::size_t>>;
	Counts count = [] {
		if constexpr (Bits <= 11) return Counts{};
		else return Counts(buckets);
	}();
	for (int shift = 0; shift < 64; shift += Bits) {
		if (!((varying >> shift) & mask)) continue;
		std::fill(count.begin(), count.end(), 0);
		for (const auto &value : values) ++count[(static_cast<std::uint64_t>(key(value)) >> shift) & mask];
		std::size_t sum = 0;
		for (auto &x : count) {
			auto n = x;
			x = sum, sum += n;
		}
		for (auto &&value : values) scratch[count[(static_cast<std::uint64_t>(key(value)) >> shift) & mask]++] = std::move(value);
		values.swap(scratch);
	}
}

template <class T, class Key>
void stable_radix_sort(std::vector<T> &values, Key key) {
	stable_radix_sort<8>(values, std::move(key));
}

namespace radix_sort_detail {
template <int Bits = 8, class T, class Key>
void sort_by_key(std::vector<T> &values, Key key) {
	using K = std::remove_cvref_t<decltype(key(std::declval<const T &>()))>;
	if constexpr (std::is_integral_v<K> && !std::is_same_v<K, bool> && sizeof(K) <= 8 && std::is_default_constructible_v<T>) {
		using U = std::make_unsigned_t<K>;
		constexpr U sign = std::is_signed_v<K> ? U(1) << (sizeof(K) * 8 - 1) : U(0);
		stable_radix_sort<Bits>(values, [&](const T &value) { return U(U(key(value)) ^ sign); });
	} else std::sort(values.begin(), values.end(), [&](const T &a, const T &b) { return key(a) < key(b); });
}
}


#line 11 "graph/bipartite_matching.hpp"

class BipartiteMatching {
public:
	struct VertexSet { std::vector<int> left, right; };
	enum class EdgeStatus : unsigned char { never, optional, forced };

private:
	int l_, r_, size_ = 0;
	bool dirty_ = false;
	std::vector<std::pair<int, int>> input_;
	std::vector<int> left_, right_;
	std::optional<bipartite_matching_detail::Analysis> analysis_;
	auto& analysis() {
		build();
		if (!analysis_) analysis_.emplace(l_, r_, input_, left_, right_);
		return *analysis_;
	}
	template<bool left_selected, bool right_selected>
	VertexSet select_vertices(const std::vector<unsigned char>& mask) const {
		VertexSet result;
		for (int u = 0; u < l_; ++u) if (bool(mask[u]) == left_selected) result.left.push_back(u);
		for (int v = 0; v < r_; ++v) if (bool(mask[l_ + v]) == right_selected) result.right.push_back(v);
		return result;
	}

	static std::vector<int> all_vertices(int n) {
		std::vector<int> result(n);
		std::iota(result.begin(), result.end(), 0);
		return result;
	}
	std::vector<int> sparse_edge_ids() const {
		std::vector<int> result;
		result.reserve(size_);
		for (int i = 0; i < edge_count(); ++i) {
			auto [u, v] = input_[i];
			if (left_[u] == v) result.push_back(i);
		}
		auto key = [&](int i) { return unsigned(input_[i].first); };
		stable_radix_sort(result, key);
		result.erase(std::unique(result.begin(), result.end(), [&](int i, int j) { return key(i) == key(j); }), result.end());
		return result;
	}
	std::vector<std::pair<int, int>> sparse_edges() const {
		std::vector<std::pair<int, int>> result;
		result.reserve(size_);
		if (edge_count() < r_) {
			for (int id : sparse_edge_ids()) result.push_back(input_[id]);
		} else {
			for (int v = 0; v < r_; ++v) if (right_[v] >= 0) result.emplace_back(right_[v], v);
			stable_radix_sort(result, [](const auto& edge) { return unsigned(edge.first); });
		}
		return result;
	}

public:
	explicit BipartiteMatching(int l, int r) : l_(l), r_(r), left_(l, -1), right_(r, -1) {
		assert(l >= 0 && r >= 0 && std::int64_t(l) + r < std::numeric_limits<int>::max());
	}
	int left_size() const { return l_; }
	int right_size() const { return r_; }
	int edge_count() const { return int(input_.size()); }
	void reserve(std::size_t m) { assert(m <= std::size_t(std::numeric_limits<int>::max())); input_.reserve(m); }
	int add_edge(int u, int v) {
		assert(0 <= u && u < l_ && 0 <= v && v < r_ && input_.size() < std::size_t(std::numeric_limits<int>::max()));
		int id = edge_count();
		input_.emplace_back(u, v);
		if (left_[u] < 0 && right_[v] < 0) left_[u] = v, right_[v] = u, ++size_;
		dirty_ = true;
		analysis_.reset();
		return id;
	}
	std::pair<int, int> get_edge(int id) const { assert(0 <= id && id < edge_count()); return input_[id]; }
	int build() {
		if (!dirty_) return size_;
		if (size_ < edge_count() && size_ < std::min(l_, r_)) {
			bool transpose = l_ > r_;
			bipartite_matching_detail::CSR graph(transpose ? r_ : l_, input_, transpose);
			size_ += bipartite_matching_detail::augment(graph, transpose ? right_ : left_, transpose ? left_ : right_);
		}
		dirty_ = false;
		return size_;
	}
	int matching_size() { return build(); }
	std::vector<std::pair<int, int>> maximum_matching() { return edges(); }
	const std::vector<int>& left_mates() { build(); return left_; }
	const std::vector<int>& right_mates() { build(); return right_; }
	bool covers_left() { return build() == l_; }
	bool covers_right() { return build() == r_; }
	std::optional<std::vector<std::pair<int, int>>> matching_covering(const VertexSet& required) const {
		if (required.left.empty() && required.right.empty()) return std::vector<std::pair<int, int>>{};
		bool covered = true;
		for (int u : required.left) { assert(0 <= u && u < l_); covered = covered && left_[u] >= 0; }
		for (int v : required.right) { assert(0 <= v && v < r_); covered = covered && right_[v] >= 0; }
		if (covered) {
			const std::size_t count = required.left.size() + required.right.size();
			if (count <= std::size_t(l_) / 16) {
				std::vector<int> ids;
				ids.reserve(count);
				ids.insert(ids.end(), required.left.begin(), required.left.end());
				for (int v : required.right) ids.push_back(right_[v]);
				stable_radix_sort(ids, [](int u) { return unsigned(u); });
				ids.erase(std::unique(ids.begin(), ids.end()), ids.end());
				std::vector<std::pair<int, int>> result;
				result.reserve(ids.size());
				for (int u : ids) result.emplace_back(u, left_[u]);
				return result;
			}
			std::vector<unsigned char> selected(l_);
			for (int u : required.left) selected[u] = 1;
			for (int v : required.right) selected[right_[v]] = 1;
			std::vector<std::pair<int, int>> result(std::min(std::size_t(size_), count));
			std::size_t i = 0;
			for (int u = 0; u < l_ && i < result.size(); ++u) {
				result[i] = {u, left_[u]};
				i += selected[u];
			}
			result.resize(i);
			return result;
		}
		return bipartite_matching_detail::matching_covering(l_, r_, input_, required.left, required.right);
	}
	std::vector<std::pair<int, int>> edges() {
		build();
		if (!size_) return {};
		if (std::min(r_, edge_count()) <= l_ / 32) return sparse_edges();
		std::vector<std::pair<int, int>> result;
		if (size_ < l_) {
			result.resize(size_);
			for (int u = 0, i = 0; i < size_; ++u) {
				result[i] = {u, left_[u]};
				i += left_[u] >= 0;
			}
		} else {
			result.reserve(size_);
			for (int u = 0; u < l_; ++u) result.emplace_back(u, left_[u]);
		}
		return result;
	}
	std::vector<int> matching_edge_ids() {
		build();
		if (!size_) return {};
		if (edge_count() <= l_ / 32) return sparse_edge_ids();
		std::vector<int> ids(l_, -1), result;
		for (int i = 0; i < edge_count(); ++i) {
			auto [u, v] = input_[i];
			if (left_[u] == v && ids[u] < 0) ids[u] = i;
		}
		if (size_ == l_) return ids;
		result.resize(size_);
		for (int u = 0, i = 0; i < size_; ++u) {
			result[i] = ids[u];
			i += ids[u] >= 0;
		}
		return result;
	}
	VertexSet minimum_vertex_cover() {
		if (!size_) return {};
		if (covers_left()) return {all_vertices(l_), {}};
		return select_vertices<false, true>(analysis().from_left);
	}
	VertexSet maximum_independent_set() {
		if (!size_) return {all_vertices(l_), all_vertices(r_)};
		if (covers_left()) return {{}, all_vertices(r_)};
		return select_vertices<true, false>(analysis().from_left);
	}
	std::optional<std::vector<int>> minimum_edge_cover() {
		build();
		if (edge_count() < l_ + r_ - size_) return std::nullopt;
		if (size_ == l_ && size_ == r_) return matching_edge_ids();
		std::vector<int> first_left(l_, -1), first_right(r_, -1);
		for (int i = 0; i < edge_count(); ++i) {
			auto [u, v] = input_[i];
			if (first_left[u] < 0) first_left[u] = i;
			if (first_right[v] < 0) first_right[v] = i;
		}
		if (std::find(first_left.begin(), first_left.end(), -1) != first_left.end() ||
			std::find(first_right.begin(), first_right.end(), -1) != first_right.end()) return std::nullopt;
		auto result = matching_edge_ids();
		for (int u = 0; u < l_; ++u) if (left_[u] < 0) result.push_back(first_left[u]);
		for (int v = 0; v < r_; ++v) if (right_[v] < 0) result.push_back(first_right[v]);
		return result;
	}
	std::optional<VertexSet> hall_witness_left() {
		if (covers_left()) return std::nullopt;
		return select_vertices<true, true>(analysis().from_left);
	}
	std::optional<VertexSet> hall_witness_right() {
		if (covers_right()) return std::nullopt;
		return select_vertices<true, true>(analysis().to_right);
	}
	std::vector<EdgeStatus> edge_classification() {
		if (size_ == edge_count()) return std::vector<EdgeStatus>(size_, EdgeStatus::forced);
		auto& a = analysis();
		a.components();
		std::vector<EdgeStatus> result(edge_count());
		for (int i = 0; i < edge_count(); ++i) {
			auto [u, v] = input_[i];
			bool flexible = a.from_left[u] || a.to_right[l_ + v] || a.component[u] == a.component[l_ + v];
			result[i] = flexible ? EdgeStatus::optional : a.matched_edge[u] == i ? EdgeStatus::forced : EdgeStatus::never;
		}
		return result;
	}
	void clear() {
		input_.clear();
		std::fill(left_.begin(), left_.end(), -1);
		std::fill(right_.begin(), right_.end(), -1);
		size_ = 0;
		dirty_ = false;
		analysis_.reset();
	}
};


#line 1 "components/fast_io_bulk.hpp"



#line 1 "components/compiler_features.hpp"



#if defined(__x86_64__) || defined(__i386__)
#define CP_X86 1
#else
#define CP_X86 0
#endif
#if CP_X86 && defined(__GNUC__) && !defined(__clang__)
#define CP_GCC_X86 1
#else
#define CP_GCC_X86 0
#endif
#if CP_X86 && (defined(__GNUC__) || defined(__clang__))
#define CP_GNU_X86 1
#else
#define CP_GNU_X86 0
#endif
#if CP_GCC_X86 && defined(__linux__) && defined(__x86_64__)
#define CP_GCC_LINUX64 1
#else
#define CP_GCC_LINUX64 0
#endif


#line 5 "components/fast_io_bulk.hpp"

#line 1 "components/fast_io_output.hpp"



#line 1 "components/fast_io.hpp"



#line 6 "components/fast_io.hpp"
#include <bit>
#line 8 "components/fast_io.hpp"
#include <charconv>
#line 11 "components/fast_io.hpp"
#include <cstdio>
#include <cstring>
#line 14 "components/fast_io.hpp"
#include <stdexcept>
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


#line 7 "components/fast_io_output.hpp"

namespace fast_io_detail {
struct BulkOutput {
	static char *small(char *out, std::uint32_t value) {
		unsigned n = 1 + (value >= 10) + (value >= 100) + (value >= 1000);
		if constexpr (std::endian::native == std::endian::little) {
			std::uint32_t word;
			std::memcpy(&word, FastOutput::quads[value].data(), 4);
			word >>= (4 - n) * 8;
			std::memcpy(out, &word, 4);
		} else std::memcpy(out, FastOutput::quads[value].data() + 4 - n, n);
		return out + n;
	}
	static char *number(char *out, std::uint32_t value) {
		if (value >= 100000000) {
			out = small(out, value / 100000000);
			value %= 100000000;
			std::memcpy(out, FastOutput::quads[value / 10000].data(), 4);
			std::memcpy(out + 4, FastOutput::quads[value % 10000].data(), 4);
			return out + 8;
		}
		if (value >= 10000) {
			out = small(out, value / 10000);
			std::memcpy(out, FastOutput::quads[value % 10000].data(), 4);
			return out + 4;
		}
		return small(out, value);
	}
	template<std::size_t Fields, class Read>
#if defined(__GNUC__) || defined(__clang__)
	[[gnu::noinline]]
#endif
	static void records(FastOutput &out, std::size_t count, Read read) {
		constexpr auto bytes = 11 * Fields;
		constexpr auto block = std::max<std::size_t>(1, (1 << 16) / bytes);
		for (std::size_t base = 0; base < count;) {
			const auto n = std::min(count - base, block);
			char *begin = out.reserve(n * bytes), *p = begin;
			for (std::size_t i = 0; i < n; ++i) {
				auto values = read(base + i);
				for (std::size_t j = 0; j < Fields; ++j) {
					p = number(p, std::uint32_t(values[j]));
					*p++ = j + 1 == Fields ? '\n' : ' ';
				}
			}
			out.length += p - begin;
			base += n;
		}
	}
	static void write(FastOutput &out, std::string_view text) {
		if (text.size() <= (1 << 16)) return out.write(text);
		if (out.length && !out.flush()) throw std::runtime_error("output failed");
		std::size_t done = 0;
		while (done < text.size()) {
			const auto written = std::fwrite(text.data() + done, 1, text.size() - done, out.file);
			if (!written) throw std::runtime_error("output failed");
			done += written;
		}
	}
};

}

template<std::size_t Fields, class Read>
void write_unsigned_records(FastOutput &output, std::size_t count, Read read) {
	static_assert(Fields > 0 && Fields <= std::numeric_limits<std::size_t>::max() / 11);
	fast_io_detail::BulkOutput::records<Fields>(output, count, std::move(read));
}


#line 10 "components/fast_io_bulk.hpp"

#if CP_GCC_LINUX64
#include <immintrin.h>
#pragma GCC push_options
_Pragma("GCC target(\"avx2\")")
#pragma GCC optimize("O3")
namespace fast_io_detail {
struct BulkInput {
	alignas(32) static inline constexpr auto rows = [] {
		std::array<std::array<unsigned char, 16>, 11> r{};
		for (int n = 0; n <= 10; ++n)
			for (int i = 0; i < 16; ++i) r[n][i] = i < 16 - n ? 128 : i - (16 - n);
		return r;
	}();
	static constexpr std::size_t kChunk = 1 << 17, kCapacity = kChunk / 4 + 66;

	static unsigned separators(__m256i bytes) {
		return unsigned(_mm256_movemask_epi8(_mm256_cmpeq_epi8(_mm256_max_epu8(bytes, _mm256_set1_epi8(' ')), _mm256_set1_epi8(' '))));
	}

	template <bool Signed = false>
	[[gnu::always_inline]] static __m256i two(const char *&p, __m256i &invalid, unsigned *signs = nullptr) {
		const auto bytes = _mm256_loadu_si256(reinterpret_cast<const __m256i *>(p));
		const unsigned sep = separators(bytes), a = std::countr_zero(sep), b = std::countr_zero(sep & (sep - 1));
		unsigned n0 = 0, n1 = 0;
		if constexpr (Signed) {
			if (a < 1 || a > 11 || b <= a + 1 || b - a - 1 > 11) [[unlikely]] {
				invalid = _mm256_set1_epi32(-1);
				p += std::min(b + 1, 32u);
				*signs = 0;
				return _mm256_setzero_si256();
			}
			n0 = p[0] == '-', n1 = p[a + 1] == '-';
			*signs = n0 | (n1 << 1);
		}
		if (a < n0 + 1 || a - n0 > 10 || b <= a + n1 + 1 || b - a - n1 - 1 > 10) [[unlikely]] {
			invalid = _mm256_set1_epi32(-1);
			p += std::min(b + 1, 32u);
			return _mm256_setzero_si256();
		}
		auto window = bytes;
		if constexpr (Signed) window = _mm256_set_m128i(_mm_loadu_si128(reinterpret_cast<const __m128i *>(p + a + 1 + n1)), _mm_loadu_si128(reinterpret_cast<const __m128i *>(p + n0)));
		else window = _mm256_inserti128_si256(bytes, _mm_loadu_si128(reinterpret_cast<const __m128i *>(p + a + 1)), 1);
		const auto control = _mm256_set_m128i(_mm_loadu_si128(reinterpret_cast<const __m128i *>(rows[b - a - n1 - 1].data())),
			_mm_loadu_si128(reinterpret_cast<const __m128i *>(rows[a - n0].data())));
		const auto digits = _mm256_shuffle_epi8(_mm256_sub_epi8(window, _mm256_set1_epi8('0')), control);
		invalid = _mm256_or_si256(invalid, _mm256_subs_epu8(digits, _mm256_set1_epi8(9)));
		p += b + 1;
		return _mm256_madd_epi16(_mm256_maddubs_epi16(digits, _mm256_set1_epi16(0x010a)), _mm256_set1_epi32(0x00010064));
	}

	template <bool Signed = false>
	static std::uint32_t one(const char *&p, bool &bad) {
		bool negative = false;
		if constexpr (Signed) negative = *p == '-', p += negative;
		const auto bytes = _mm_loadu_si128(reinterpret_cast<const __m128i *>(p));
		const auto spaces = _mm_cmpeq_epi8(_mm_max_epu8(bytes, _mm_set1_epi8(' ')), _mm_set1_epi8(' '));
		const unsigned n = std::countr_zero(unsigned(_mm_movemask_epi8(spaces)) | 0x10000u);
		if (n < 1 || n > 10) [[unlikely]] {
			bad = true;
			p += std::min(n + 1, 16u);
			return 0;
		}
		const auto digits = _mm_shuffle_epi8(_mm_sub_epi8(bytes, _mm_set1_epi8('0')),
			_mm_loadu_si128(reinterpret_cast<const __m128i *>(rows[n].data())));
		const auto invalid = _mm_subs_epu8(digits, _mm_set1_epi8(9));
		bad |= !_mm_testz_si128(invalid, invalid);
		const auto groups = _mm_madd_epi16(_mm_maddubs_epi16(digits, _mm_set1_epi16(0x010a)), _mm_set1_epi32(0x00010064));
		const auto halves = _mm_madd_epi16(_mm_packus_epi32(groups, groups), _mm_set1_epi32(0x00012710));
		const std::uint64_t value = std::uint64_t(unsigned(_mm_cvtsi128_si32(halves))) * 100000000 + unsigned(_mm_extract_epi32(halves, 1));
		if constexpr (Signed) bad |= value > 2147483647ULL + negative;
		else bad |= value > 0xffffffffULL;
		p += n + 1;
		return negative ? 0u - std::uint32_t(value) : std::uint32_t(value);
	}

	static const char *after_separator(const char *p) {
		const unsigned mask = separators(_mm256_loadu_si256(reinterpret_cast<const __m256i *>(p)));
		return mask ? p + std::countr_zero(mask) + 1 : nullptr;
	}

	template <bool Signed = false>
	static std::size_t lockstep(const char *(&streams)[4], const char *const (&end)[4], unsigned *const (&out)[4], __m256i &invalid) {
		const char *p[4] = {streams[0], streams[1], streams[2], streams[3]};
		std::size_t done = 0;
		for (;;) {
			std::ptrdiff_t left = end[0] - p[0];
			for (int k = 1; k < 4; ++k) left = std::min(left, end[k] - p[k]);
			const auto steps = std::min(left / 33, std::ptrdiff_t((kCapacity - done) / 2));
			if (steps <= 0) break;
			for (auto j = steps; j; --j, done += 2) {
				unsigned signs0 = 0, signs1 = 0, signs2 = 0, signs3 = 0;
				const auto g0 = two<Signed>(p[0], invalid, &signs0), g1 = two<Signed>(p[1], invalid, &signs1), g2 = two<Signed>(p[2], invalid, &signs2), g3 = two<Signed>(p[3], invalid, &signs3);
				const auto k = _mm256_set1_epi32(0x00012710);
				const auto h01 = _mm256_castsi256_ps(_mm256_madd_epi16(_mm256_packus_epi32(g0, g1), k));
				const auto h23 = _mm256_castsi256_ps(_mm256_madd_epi16(_mm256_packus_epi32(g2, g3), k));
				const auto high = _mm256_castps_si256(_mm256_shuffle_ps(h01, h23, 0x88));
				const auto low = _mm256_castps_si256(_mm256_shuffle_ps(h01, h23, 0xdd));
				auto max_high = _mm256_set1_epi32(42), max_low = _mm256_set1_epi32(94967295);
				auto signs = _mm256_setzero_si256();
				if constexpr (Signed) {
					signs = _mm256_setr_epi32(signs0 & 1, signs1 & 1, signs2 & 1, signs3 & 1, signs0 >> 1, signs1 >> 1, signs2 >> 1, signs3 >> 1);
					max_high = _mm256_set1_epi32(21), max_low = _mm256_add_epi32(_mm256_set1_epi32(47483647), signs);
				}
				const auto overflow = _mm256_or_si256(_mm256_cmpgt_epi32(high, max_high),
					_mm256_and_si256(_mm256_cmpeq_epi32(high, max_high), _mm256_cmpgt_epi32(low, max_low)));
				invalid = _mm256_or_si256(invalid, overflow);
				auto value = _mm256_add_epi32(_mm256_mullo_epi32(high, _mm256_set1_epi32(100000000)), low);
				if constexpr (Signed) {
					const auto mask = _mm256_sub_epi32(_mm256_setzero_si256(), signs);
					value = _mm256_sub_epi32(_mm256_xor_si256(value, mask), mask);
				}
				const auto q = _mm256_permutevar8x32_epi32(value, _mm256_setr_epi32(0, 4, 1, 5, 2, 6, 3, 7));
				const auto q01 = _mm256_castsi256_si128(q), q23 = _mm256_extracti128_si256(q, 1);
				_mm_storel_epi64(reinterpret_cast<__m128i *>(out[0] + done), q01);
				_mm_storeh_pd(reinterpret_cast<double *>(out[1] + done), _mm_castsi128_pd(q01));
				_mm_storel_epi64(reinterpret_cast<__m128i *>(out[2] + done), q23);
				_mm_storeh_pd(reinterpret_cast<double *>(out[3] + done), _mm_castsi128_pd(q23));
			}
		}
		for (int k = 0; k < 4; ++k) streams[k] = p[k];
		return done;
	}

	template <bool Signed = false, class Emit>
	static std::size_t chunk_blocks(const char *&p, const char *limit, std::size_t count, unsigned *const (&out)[4], Emit &&emit) {
		const auto bytes = std::min({kChunk, 2 * (count - 32), std::size_t(limit - p) - 64}) & ~std::size_t(3);
		const std::size_t stream = bytes / 4;
		const char *p1 = after_separator(p + stream), *p2 = after_separator(p + 2 * stream);
		const char *p3 = after_separator(p + 3 * stream), *last = after_separator(p + bytes);
		if (!p1 || !p2 || !p3 || !last) return 0;
		const char *s[4] = {p, p1, p2, p3}, *const end[4] = {p1, p2, p3, last};
		auto invalid = _mm256_setzero_si256();
		const auto done = lockstep<Signed>(s, end, out, invalid);
		bool bad = !_mm256_testz_si256(invalid, invalid);
		std::size_t n[4];
		for (int k = 0; k < 4; ++k) {
			n[k] = done;
			while (s[k] < end[k] && n[k] < kCapacity) out[k][n[k]++] = one<Signed>(s[k], bad);
			bad |= s[k] != end[k];
		}
		const auto parsed = n[0] + n[1] + n[2] + n[3];
		if (bad || parsed > count) return 0;
		for (int k = 0; k < 4; ++k) emit(out[k], n[k]);
		p = last;
		return parsed;
	}

	static std::size_t chunk(const char *&p, const char *limit, unsigned *dst, std::size_t count, unsigned *scratch) {
		unsigned *const out[4] = {dst, scratch, scratch + kCapacity, scratch + 2 * kCapacity};
		bool first = true;
		unsigned *next = dst;
		return chunk_blocks(p, limit, count, out, [&](const unsigned *values, std::size_t n) {
			if (!first) std::memcpy(next, values, n * sizeof(unsigned));
			first = false;
			next += n;
		});
	}

	template <bool Signed = false, class Emit>
	static void read_blocks(FastInput &in, std::size_t count, Emit emit) {
		std::unique_ptr<unsigned[]> scratch;
		std::size_t done = 0;
		bool chunks = true;
		while (done < count) {
			const char *p = in.current;
			while (p != in.end && static_cast<unsigned char>(*p) <= ' ') ++p;
			while (chunks && count - done >= 1024 && in.end - p >= 1088) {
				const auto stride = std::min(kCapacity, count / 4 * 2 + 66);
				if (!scratch) scratch = std::make_unique_for_overwrite<unsigned[]>(4 * stride);
				unsigned *const out[4] = {scratch.get(), scratch.get() + stride, scratch.get() + 2 * stride, scratch.get() + 3 * stride};
				const auto parsed = chunk_blocks<Signed>(p, in.end, count - done, out, emit);
				if (!parsed) {
					chunks = false;
					break;
				}
				done += parsed;
			}
			unsigned tail[64];
			std::size_t used = 0;
			while (!Signed && done + 2 <= count && in.end - p >= 32) {
				const char *next = p;
				auto invalid = _mm256_setzero_si256();
				const auto groups = two(next, invalid);
				if (!_mm256_testz_si256(invalid, invalid)) break;
				const auto halves = _mm256_madd_epi16(_mm256_packus_epi32(groups, groups), _mm256_set1_epi32(0x00012710));
				const unsigned h0 = _mm256_extract_epi32(halves, 0), l0 = _mm256_extract_epi32(halves, 1);
				const unsigned h1 = _mm256_extract_epi32(halves, 4), l1 = _mm256_extract_epi32(halves, 5);
				if (h0 > 42 || (h0 == 42 && l0 > 94967295) || h1 > 42 || (h1 == 42 && l1 > 94967295)) break;
				tail[used++] = h0 * 100000000 + l0;
				tail[used++] = h1 * 100000000 + l1;
				if (used == 64) {
					emit(tail, used);
					used = 0;
				}
				done += 2;
				p = next;
			}
			if (used) emit(tail, used);
			in.current = p;
			if (done < count) {
				std::conditional_t<Signed, std::int32_t, unsigned> value = 0;
				in.read(value);
				emit(reinterpret_cast<unsigned *>(&value), 1);
				++done;
			}
		}
	}

	static void read(FastInput &in, unsigned *out, std::size_t count) {
		read_blocks(in, count, [&](const unsigned *values, std::size_t n) {
			std::memcpy(out, values, n * sizeof(unsigned));
			out += n;
		});
	}

};
}
#pragma GCC pop_options
#endif


namespace fast_io_detail {
#if CP_GCC_LINUX64
inline bool bulk_available() {
#if defined(__AVX2__)
	return true;
#else
	return __builtin_cpu_supports("avx2");
#endif
}
#endif
template <class Emit, class T, std::size_t... I>
void emit_record(Emit &emit, const T *values, std::index_sequence<I...>) {
	emit(values[I]...);
}
}

template <class Emit>
void read_unsigned_blocks(FastInput &input, std::size_t count, Emit emit) {
#if CP_GCC_LINUX64
	if (fast_io_detail::bulk_available()) {
		fast_io_detail::BulkInput::read_blocks(input, count, emit);
		return;
	}
#endif
	std::uint32_t values[64];
	while (count) {
		const auto n = std::min<std::size_t>(count, 64);
		for (std::size_t i = 0; i < n; ++i) input.read(values[i]);
		emit(values, n);
		count -= n;
	}
}

inline void read_unsigned(FastInput &input, std::span<std::uint32_t> out) {
	read_unsigned_blocks(input, out.size(), [&](const std::uint32_t *values, std::size_t count) {
		std::memcpy(out.data(), values, count * sizeof(std::uint32_t));
		out = out.subspan(count);
	});
}

template <std::size_t Fields, class Emit>
void read_unsigned_records(FastInput &input, std::size_t count, Emit emit) {
	static_assert(Fields > 0);
	if (count > std::numeric_limits<std::size_t>::max() / Fields) throw std::length_error("input size");
	std::array<std::uint32_t, Fields> pending;
	std::size_t used = 0;
	constexpr auto indices = std::make_index_sequence<Fields>();
	read_unsigned_blocks(input, count * Fields, [&](const std::uint32_t *values, std::size_t n) {
		std::size_t i = 0;
		if (used) {
			while (used < Fields && i < n) pending[used++] = values[i++];
			if (used == Fields) {
				fast_io_detail::emit_record(emit, pending.data(), indices);
				used = 0;
			}
		}
		for (; i < n && n - i >= Fields; i += Fields) fast_io_detail::emit_record(emit, values + i, indices);
		while (i < n) pending[used++] = values[i++];
	});
}

template <class Emit>
void read_signed_blocks(FastInput &input, std::size_t count, Emit emit) {
#if CP_GCC_LINUX64
	if (fast_io_detail::bulk_available()) {
		fast_io_detail::BulkInput::read_blocks<true>(input, count, [&](const unsigned *values, std::size_t n) {
			emit(reinterpret_cast<const std::int32_t *>(values), n);
		});
		return;
	}
#endif
	std::int32_t values[64];
	while (count) {
		const auto n = std::min<std::size_t>(count, 64);
		for (std::size_t i = 0; i < n; ++i) input.read(values[i]);
		emit(values, n);
		count -= n;
	}
}

template <std::size_t Fields, class Emit>
void read_signed_records(FastInput &input, std::size_t count, Emit emit) {
	static_assert(Fields > 0);
	if (count > std::numeric_limits<std::size_t>::max() / Fields) throw std::length_error("input size");
	std::array<std::int32_t, Fields> pending;
	std::size_t used = 0;
	constexpr auto indices = std::make_index_sequence<Fields>();
	read_signed_blocks(input, count * Fields, [&](const std::int32_t *values, std::size_t n) {
		std::size_t i = 0;
		if (used) {
			while (used < Fields && i < n) pending[used++] = values[i++];
			if (used == Fields) {
				fast_io_detail::emit_record(emit, pending.data(), indices);
				used = 0;
			}
		}
		for (; i < n && n - i >= Fields; i += Fields) fast_io_detail::emit_record(emit, values + i, indices);
		while (i < n) pending[used++] = values[i++];
	});
}


#line 5 "test/bipartite_matching.test.cpp"

int main() {
	FastInput in;
	FastOutput out;
	int l = 0, r = 0, m = 0;
	in.read(l), in.read(r), in.read(m);
	BipartiteMatching graph(l, r);
	graph.reserve(m);
	read_unsigned_records<2>(in, m, [&](int u, int v) { graph.add_edge(u, v); });
	out.println(graph.build());
	const auto matching = graph.edges();
	write_unsigned_records<2>(out, matching.size(), [&](std::size_t i) {
		return std::array{matching[i].first, matching[i].second};
	});
}
