#ifndef K_SHORTEST_WALK_HPP
#define K_SHORTEST_WALK_HPP

#include "../components/dijkstra_queue.hpp"
#include "../components/directed_csr.hpp"
#include <algorithm>
#include <array>
#include <bit>
#include "../components/assert.hpp"
#include <cstddef>
#include <cstdint>
#include <iterator>
#include <limits>
#include <memory>
#include <stdexcept>
#include <type_traits>
#include <utility>
#include <vector>

namespace k_shortest_walk_detail {
template<class T, class G>
bool small(const G &g, int start, int target, int k, T inf, std::vector<T> &answer) {
	struct State { T cost; int v; };
	auto compare = [](const State &x, const State &y) { return x.cost > y.cost; };
	State heap[64];
	heap[0] = {0, start};
	int size = 1, count[16]{};
	answer.reserve(k);
	for (int steps = 0; size; ++steps) {
		if (steps == 128) return false;
		std::pop_heap(heap, heap + size, compare);
		const auto [cost, v] = heap[--size];
		if (count[v] == k) continue;
		++count[v];
		if (v == target) {
			answer.push_back(cost);
			if (int(answer.size()) == k) return true;
		}
		const auto &edges = g[v];
		if (edges.size() > std::size_t(64 - size)) return false;
		for (const auto &[to, w] : edges) {
			assert(0 <= to && to < int(g.size()) && w >= 0);
			if (count[to] == k || shortest_path_detail::reaches_limit(w, T(inf - cost))) continue;
			heap[size++] = {T(cost + T(w)), to};
			std::push_heap(heap, heap + size, compare);
		}
	}
	return true;
}

template<class T>
class FourAryQueue {
	using State = std::uint64_t;
	std::unique_ptr<State[]> data;
	T base;
	int n = 3;
	void put(int i, State key) {
		while (key < data[i / 4 + 2]) {
			data[i] = data[i / 4 + 2];
			i = i / 4 + 2;
		}
		data[i] = key;
	}

  public:
	FourAryQueue(int k, T base) : data(std::make_unique_for_overwrite<State[]>(2 * k + 6)), base(base) {
		data[2] = 0;
		std::fill_n(data.get() + 3, 2 * k + 3, std::numeric_limits<State>::max());
	}
	bool empty() const { return n == 3; }
	void push(T cost, int id) {
		put(n++, std::uint64_t(cost - base) << 16 | std::uint32_t(id));
	}
	std::pair<T, int> pop() {
		const State first = data[3], last = data[--n];
		data[n] = std::numeric_limits<State>::max();
		int i = 3;
		while (4 * i - 8 < n) {
			const int j = 4 * i - 8;
			const State a = data[j], b = data[j + 1], c = data[j + 2], d = data[j + 3];
			const State x = std::min(a, b), y = std::min(c, d);
			data[i] = std::min(x, y);
			i = j + (x <= y ? int(b < a) : 2 + int(d < c));
		}
		if (!empty()) put(i, last);
		return {T(base + T(first >> 16)), int(first & 65535)};
	}
};

template<class T>
class PackedRadixQueue {
	using State = std::uint64_t;
	static constexpr int bits = 4, radix = 1 << bits, levels = (64 + bits - 1) / bits;
	std::vector<State> buckets[levels * radix], equal;
	T low[levels * radix];
	std::uint32_t used[levels]{}, active = 0;
	std::uint64_t last = 0;

public:
	bool empty() const { return !active && equal.empty(); }
	void push(T cost, int id) {
		const auto diff = std::uint64_t(cost) ^ last;
		const State state = std::uint64_t(cost) << 32 | std::uint32_t(id);
		if (!diff) {
			equal.push_back(state);
			return;
		}
		const int level = int(std::bit_width(diff) - 1) / bits;
		const int digit = (std::uint64_t(cost) >> (level * bits)) & (radix - 1);
		const int i = level * radix + digit;
		auto &bucket = buckets[i];
		if (bucket.empty()) {
			used[level] |= 1u << digit;
			active |= 1u << level;
			low[i] = cost;
		} else low[i] = std::min(low[i], cost);
		bucket.push_back(state);
	}
	std::pair<T, int> pop() {
		if (equal.empty()) {
			const int level = std::countr_zero(active);
			const int i = level * radix + std::countr_zero(used[level]);
			used[level] &= used[level] - 1;
			if (!used[level]) active &= active - 1;
			auto &bucket = buckets[i];
			const auto top = bucket.back();
			last = low[i];
			if (bucket.size() == 1) {
				bucket.clear();
				return {T(last), int(std::uint32_t(top))};
			}
			for (const auto state : bucket) {
				const auto delta = std::uint32_t(std::uint32_t(state >> 32) - std::uint32_t(last));
				push(T(last + delta), int(std::uint32_t(state)));
			}
			bucket.clear();
		}
		const auto top = equal.back();
		equal.pop_back();
		return {T(last), int(std::uint32_t(top))};
	}
};

template<class T> class SidetrackHeap {
  public:
	struct Node { T cost; int to, left = 0, right = 0, rank = 1; };
	std::vector<Node> nodes{{T(0), 0, 0, 0, 0}};
	int make(Node node) {
		if (nodes.size() == std::size_t(std::numeric_limits<int>::max()))
			throw std::length_error("K shortest walk heap");
		int id = int(nodes.size());
		nodes.push_back(std::move(node));
		return id;
	}
	int meld(int first, int b) {
		int count = int(nodes.size()) - first;
		if (!count) return b;
		if (count > 1) {
			std::make_heap(nodes.begin() + first, nodes.end(), [](const Node &x, const Node &y) { return x.cost > y.cost; });
			for (int j = count / 2; j-- > 0;) {
				auto &node = nodes[first + j];
				node.left = first + 2 * j + 1;
				if (2 * j + 2 < count) {
					node.right = node.left + 1;
					node.rank = nodes[node.right].rank + 1;
				}
			}
		}
		int a = first;
		std::array<int, 64> path;
		int depth = 0;
		while (a && b) {
			if (nodes[b].cost < nodes[a].cost) std::swap(a, b);
			path[depth++] = a;
			a = nodes[a].right;
		}
		int root = a ? a : b;
		while (depth) {
			int id = path[--depth];
			if (id < first) id = make(nodes[id]);
			auto &node = nodes[id];
			node.right = root;
			if ((nodes[node.left].rank) < nodes[root].rank) std::swap(node.left, node.right);
			node.rank = nodes[node.right].rank + 1;
			root = id;
		}
		return root;
	}
};

template<class T>
std::vector<T> series(T first, T cycle, int k, T inf) {
	if (!cycle) return std::vector<T>(k, first);
	const T bound = (inf - 1 - first) / cycle;
	if (shortest_path_detail::reaches_limit(k - 1, bound)) k = int(bound) + 1;
	std::vector<T> result(k);
	result[0] = first;
	for (int i = 1; i < k; ++i) result[i] = result[i - 1] + cycle;
	return result;
}

template<class T, class G>
std::vector<T> general(const G &g, int start, int target, int k, T inf) {
	using W = std::remove_cvref_t<decltype((*std::begin(g[0])).second)>;
	const int n = int(g.size());
	if (start != target) {
		const auto &first = g[start];
		if (!first.size()) return {};
		if (k == 1 && first.size() == 1) {
			const auto &[to, weight] = *std::begin(first);
			assert(0 <= to && to < n && weight >= 0);
			if (to == target && !shortest_path_detail::reaches_limit(weight, inf)) return std::vector<T>(1, T(weight));
		}
	}
	bool split = false;
	auto orbit = [&](const auto &graph) -> std::vector<T> {
		int v = start;
		T cost = 0;
		auto next = [&]() {
			const auto &row = graph[v];
			if (row.size() != 1) {
				split = row.size() > 1;
				return false;
			}
			const auto &[to, weight] = *std::begin(row);
			assert(0 <= to && to < n && weight >= 0);
			if (shortest_path_detail::reaches_limit(weight, T(inf - cost))) return false;
			cost += T(weight);
			v = to;
			return true;
		};
		for (int i = 0; v != target; ++i)
			if (i == n || !next() || v == start) return {};
		if (k == 1) return {cost};
		T first = cost;
		for (int i = 0; ; ++i) {
			if (i == n || !next()) return {first};
			if (v == target) break;
		}
		return series(first, T(cost - first), k, inf);
	};
	std::size_t m = 0;
	int branching = 0;
	for (int v = 0; v < n; ++v) {
		auto degree = g[v].size();
		m += degree;
		branching += degree > 1;
	}
	if (!branching) return orbit(g);
	if (branching < 8 && n > 16) {
		auto result = orbit(g);
		if (!split) return result;
		if (result.empty()) {
			std::vector<int> pred(n, -1);
			for (int from = 0; from < n; ++from)
				for (const auto &[to, w] : g[from]) {
					assert(0 <= to && to < n && w >= 0);
					pred[to] = pred[to] == -1 ? from : -2;
				}
			int v = target;
			for (int i = 0; v != start && v != -2; ++i) {
				if (v == -1 || i == n) return {};
				v = pred[v];
			}
		}
	}
	if (n <= 16 && k <= 16 && m <= 64) {
		std::vector<T> answer;
		if (k_shortest_walk_detail::small(g, start, target, k, inf, answer)) return answer;
	}
	if (k == 1 && (m > std::size_t(n) || branching < 8)) {
		std::vector<T> d(n, inf);
		shortest_path_detail::DistanceQueue<T> q;
		q.push(0, start);
		d[start] = 0;
		while (!q.empty()) {
			auto [cost, v] = q.pop();
			if (d[v] != cost) continue;
			if (cost >= d[target]) break;
			for (const auto &[to, weight] : g[v]) {
				assert(0 <= to && to < n && weight >= 0);
				if (shortest_path_detail::reaches_limit(weight, T(d[target] - cost))) continue;
				T next = cost + T(weight);
				if (d[to] <= next) continue;
				d[to] = next;
				if (to != target && g[to].size()) q.push(next, to);
			}
		}
		if (d[target] == inf) return {};
		return {d[target]};
	}
	std::vector<int> order;
	order.reserve(n);
	if (start != target && branching >= 8) {
		std::vector<unsigned char> seen(n);
		seen[start] = 1;
		order.push_back(start);
		std::size_t head = 0, budget = std::min<std::size_t>(m / 16, 1024);
		while (head < order.size() && !seen[target]) {
			const auto &row = g[order[head]];
			if (row.size() > budget) break;
			budget -= row.size();
			++head;
			for (const auto &[to, weight] : row) {
				assert(0 <= to && to < n && weight >= 0);
				if (seen[to]) continue;
				seen[to] = 1;
				order.push_back(to);
			}
		}
		if (head == order.size() && !seen[target]) return {};
		order.clear();
	}
	std::vector<std::size_t> offset(std::size_t(n) + 1);
	for (int v = 0; v < n; ++v)
		for (const auto &[to, weight] : g[v]) {
			assert(0 <= to && to < n && weight >= 0);
			++offset[to];
		}
	for (int v = 0; v < n; ++v) offset[v + 1] += offset[v];
	struct Back { int from; W weight; };
	auto back = std::make_unique_for_overwrite<Back[]>(m);
	for (int v = 0; v < n; ++v)
		for (const auto &[to, weight] : g[v]) back[--offset[to]] = {v, weight};
	std::vector<T> distance(n, inf);
	std::vector<int> parent(n, -1);
	distance[target] = 0;
	{
		shortest_path_detail::DistanceQueue<T> queue;
		queue.push(0, target);
		while (!queue.empty()) {
			auto [cost, v] = queue.pop();
			if (cost != distance[v]) continue;
			if (k == 1 && v == start) return {cost};
			order.push_back(v);
			for (auto e = offset[v]; e < offset[v + 1]; ++e) {
				const auto &[to, weight] = back[e];
				if (shortest_path_detail::reaches_limit(weight, T(inf - cost))) continue;
				T next = cost + T(weight);
				if (next >= distance[to]) continue;
				distance[to] = next;
				parent[to] = v;
				queue.push(next, to);
			}
		}
	}
	if (distance[start] == inf) return {};
	for (const auto &[to, weight] : g[target])
		if (!weight && !distance[to]) return std::vector<T>(k, distance[start]);
	std::vector<T> answer{distance[start]};
	if (k == 1) return answer;
	k_shortest_walk_detail::SidetrackHeap<T> heap;
	if (m < std::size_t(std::numeric_limits<int>::max())) heap.nodes.reserve(m + 1 + m / 8);
	std::vector<int> roots(n);
	using Compare = std::common_type_t<T, W>;
	T largest = 0;
	for (int v : order) {
		int first = int(heap.nodes.size());
		bool skipped = false;
		for (const auto &[to, weight] : g[v]) {
			if (distance[to] == inf) continue;
			if (!skipped && to == parent[v] && Compare(weight) == Compare(distance[v] - distance[to])) {
				skipped = true;
				continue;
			}
			T extra;
			if (distance[to] >= distance[v]) {
				extra = distance[to] - distance[v];
				if (shortest_path_detail::reaches_limit(weight, T(inf - extra))) continue;
				extra += T(weight);
			} else {
				Compare difference = Compare(weight) - Compare(distance[v] - distance[to]);
				if (shortest_path_detail::reaches_limit(difference, inf)) continue;
				extra = T(difference);
			}
			largest = std::max(largest, extra);
			heap.make({extra, to});
		}
		int inherited = parent[v] == -1 ? 0 : roots[parent[v]];
		roots[v] = heap.meld(first, inherited);
	}
	auto enumerate = [&](auto &&queue) {
		auto push = [&](T cost, int id) {
			if (id && heap.nodes[id].cost < inf - cost) queue.push(cost + heap.nodes[id].cost, id);
		};
		push(distance[start], roots[start]);
		if (!queue.empty()) answer.reserve(std::min(std::size_t(k), m));
		while (int(answer.size()) < k && !queue.empty()) {
			auto [cost, id] = queue.pop();
			answer.push_back(cost);
			if (int(answer.size()) == k) break;
			const auto &node = heap.nodes[id];
			push(cost, roots[node.to]);
			push(cost - node.cost, node.left);
			push(cost - node.cost, node.right);
		}
	};
	if (k <= 1024 && heap.nodes.size() <= 65536 &&
		!shortest_path_detail::reaches_limit(largest, std::uint64_t(1) << 38))
		enumerate(k_shortest_walk_detail::FourAryQueue<T>(k, distance[start]));
	else if (sizeof(T) <= 8 && !shortest_path_detail::reaches_limit(largest, std::uint64_t(1) << 32))
		enumerate(k_shortest_walk_detail::PackedRadixQueue<T>());
	else enumerate(shortest_path_detail::DistanceQueue<T>());
	return answer;
}
}

template<class Distance = std::int64_t, class G>
std::vector<Distance> k_shortest_walk(const G &g, int start, int target, int k,
	Distance inf = std::numeric_limits<Distance>::max()) {
	using T = Distance;
	using W = std::remove_cvref_t<decltype((*std::begin(g[0])).second)>;
	static_assert(std::numeric_limits<T>::is_integer && std::numeric_limits<T>::is_bounded &&
		sizeof(T) <= 16 && !std::is_same_v<T, bool>);
	static_assert(std::numeric_limits<W>::is_integer && std::numeric_limits<W>::is_bounded &&
		sizeof(W) <= 16 && !std::is_same_v<W, bool>);
	assert(k >= 0 && inf > 0);
	if (!k) return {};
	assert(std::size_t(g.size()) <= std::size_t(std::numeric_limits<int>::max()));
	int n = int(g.size());
	assert(0 <= start && start < n && 0 <= target && target < n);
	if (start == target && k == 1) return std::vector<T>(1);
	if constexpr (requires { directed_csr_detail::Access::has_single_edge_layout(g); })
		if (directed_csr_detail::Access::has_single_edge_layout(g)) {
			auto view = directed_csr_detail::Access::single_edge_view(g);
			const auto *p = view.arcs.data();
			auto distance = [&](int from) {
				T cost = 0;
				int v = from;
				for (int i = 0; i < n && v != view.gap; ++i) {
					const auto &[to, w] = p[unsigned(v) - (unsigned(v) > unsigned(view.gap))];
					assert(0 <= to && to < n && w >= 0);
					if constexpr (std::numeric_limits<T>::digits - std::numeric_limits<W>::digits < std::numeric_limits<int>::digits)
						if (shortest_path_detail::reaches_limit(w, T(inf - cost))) return inf;
					cost += T(w);
					if (to == target) return std::min(cost, inf);
					if (to == from) break;
					v = to;
				}
				return inf;
			};
			const T first = start == target ? T(0) : distance(start);
			if (first == inf) return {};
			if (k == 1 || view.gap == target) return {first};
			const T cycle = distance(target);
			if (cycle >= inf - first) return {first};
			return k_shortest_walk_detail::series(first, cycle, k, inf);
		}
	return k_shortest_walk_detail::general(g, start, target, k, inf);
}

#endif
