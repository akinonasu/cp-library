#ifndef K_SHORTEST_WALK_HPP
#define K_SHORTEST_WALK_HPP

#include "../components/dijkstra_queue.hpp"
#include "../components/directed_csr.hpp"
#include <algorithm>
#include <array>
#include <cassert>
#include <cstddef>
#include <cstdint>
#include <iterator>
#include <limits>
#include <stdexcept>
#include <type_traits>
#include <utility>
#include <vector>

namespace k_shortest_walk_detail {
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
	auto orbit = [&](const auto &graph) {
		std::vector<T> result;
		int v = start, steps = 0;
		T cost = 0;
		for (;;) {
			if (v == target) {
				if (!result.empty()) {
					T cycle = cost - result.front();
					for (;;) {
						result.push_back(cost);
						if (int(result.size()) == k || cycle >= inf - cost) return result;
						cost += cycle;
					}
				}
				result.push_back(cost);
				if (k == 1) return result;
				steps = 0;
			}
			const auto &row = graph[v];
			if (steps == n || row.size() == 0) return result;
			const auto &[to, weight] = *std::begin(row);
			assert(0 <= to && to < n && weight >= 0);
			if (shortest_path_detail::reaches_limit(weight, T(inf - cost))) return result;
			cost += T(weight);
			v = to;
			++steps;
		}
	};
	if constexpr (requires { directed_csr_detail::Access::has_single_edge_layout(g); })
		if (directed_csr_detail::Access::has_single_edge_layout(g))
			return orbit(directed_csr_detail::Access::single_edge_view(g));
	std::size_t m = 0;
	bool functional = true;
	for (int v = 0; v < n; ++v) {
		auto degree = g[v].size();
		m += degree;
		functional &= degree <= 1;
	}
	if (functional) return orbit(g);
	std::vector<int> order;
	order.reserve(n);
	if (start != target) {
		std::vector<unsigned char> seen(n);
		seen[start] = 1;
		order.push_back(start);
		std::size_t head = 0, budget = m / 16;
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
	DirectedCSR<W> reverse(n, m, [&](auto emit) {
		for (int v = 0; v < n; ++v)
			for (const auto &[to, weight] : g[v]) {
				assert(0 <= to && to < n && weight >= 0);
				emit(typename DirectedCSR<W>::Edge{to, v, weight});
			}
	});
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
			for (const auto &[to, weight] : reverse[v]) {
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
	std::vector<T> answer{distance[start]};
	if (k == 1) return answer;
	k_shortest_walk_detail::SidetrackHeap<T> heap;
	if (m < std::size_t(std::numeric_limits<int>::max())) heap.nodes.reserve(m + 1 + m / 8);
	std::vector<int> roots(n);
	using Compare = std::common_type_t<T, W>;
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
			heap.make({extra, to});
		}
		int inherited = parent[v] == -1 ? 0 : roots[parent[v]];
		roots[v] = heap.meld(first, inherited);
	}
	shortest_path_detail::DistanceQueue<T> queue;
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
	return answer;
}

#endif
