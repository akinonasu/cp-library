#ifndef FLOW_GRAPH_HPP
#define FLOW_GRAPH_HPP

#include <algorithm>
#include "assert.hpp"
#include <cstddef>
#include <limits>
#include <memory>
#include <type_traits>
#include <vector>

namespace flow_detail {
template<class Total>
using CostSum = std::conditional_t<std::is_integral_v<Total> || std::is_same_v<Total, __int128_t>, __uint128_t, Total>;

template<class Cap> struct Graph {
	struct Arc { int to; Cap cap; };
	int n;
	std::vector<Arc> arcs;
	std::vector<int> start, order;
	bool built = false;
	explicit Graph(int n = 0) : n(n) { assert(n >= 0); }
	void reserve(std::size_t m) { assert(m <= std::size_t(std::numeric_limits<int>::max() / 2)); arcs.reserve(2 * m); }
	int add_edge(int from, int to, Cap cap) {
		assert(0 <= from && from < n && 0 <= to && to < n && cap >= 0);
		assert(arcs.size() <= std::size_t(std::numeric_limits<int>::max() - 2));
		int id = int(arcs.size());
		arcs.push_back({to, cap});
		arcs.push_back({from, Cap(0)});
		built = false;
		return id / 2;
	}
	void build() {
		if (built) return;
		start.assign(std::size_t(n) + 1, 0);
		for (std::size_t i = 0; i < arcs.size(); ++i) ++start[arcs[i ^ 1].to + 1];
		for (int v = 0; v < n; ++v) start[v + 1] += start[v];
		order.resize(arcs.size());
		for (int i = 0; i < int(arcs.size()); ++i) order[start[arcs[i ^ 1].to]++] = i;
		std::move_backward(start.begin(), start.end() - 1, start.end());
		start[0] = 0;
		built = true;
	}
	void reset_flow() {
		for (std::size_t i = 0; i < arcs.size(); i += 2) arcs[i].cap += arcs[i + 1].cap, arcs[i + 1].cap = 0;
	}
};

template<bool Single = false, class Cap, class Allow>
[[gnu::noinline]] Cap dinic(Graph<Cap>& g, int s, int t, Cap limit, Allow allow, bool* resume = nullptr, int depth_limit = 24) {
	std::vector<int> level(g.n);
	auto iter = std::make_unique_for_overwrite<int[]>(g.n);
	auto queue = std::make_unique_for_overwrite<int[]>(g.n);
	struct Frame { int v, incoming; Cap limit, sent; };
	std::vector<Frame> stack;
	if (resume) *resume = false;
	int phases = 0;
	Cap total = 0;
	while (total < limit) {
		if (phases) std::fill(level.begin(), level.end(), 0);
		level[s] = 1, level[t] = -1;
		int left = 1, right = -1;
		int lo = 0, hi = g.n, prefix = 1, suffix = g.n - 1;
		queue[0] = s, queue[suffix] = t;
		int forward_work = g.start[s + 1] - g.start[s], reverse_work = g.start[t + 1] - g.start[t];
		auto expand = [&]<bool Reverse>() {
			constexpr int step = Reverse ? -1 : 1;
			int end = Reverse ? suffix : prefix;
			int& head = Reverse ? hi : lo;
			int& tail = Reverse ? suffix : prefix;
			int& depth = Reverse ? right : left;
			int work = 0;
			while (head != end) {
				int v = Reverse ? queue[--head] : queue[head++];
				for (int j = g.start[v]; j < g.start[v + 1]; ++j) {
					int id = g.order[j], u = g.arcs[id].to;
					if (level[u] * step > 0 || !g.arcs[id ^ Reverse].cap || !allow(id ^ Reverse)) continue;
					if (level[u]) return true;
					level[u] = depth + step;
					if constexpr (Reverse) queue[--tail] = u;
					else queue[tail++] = u;
					work += g.start[u + 1] - g.start[u];
				}
			}
			(Reverse ? reverse_work : forward_work) = work;
			depth += step;
			return false;
		};
		while (forward_work && reverse_work) {
			if (!Single && resume && (left - right >= depth_limit || phases >= 10)) {
				*resume = true;
				return total;
			}
			if (forward_work <= reverse_work ? expand.template operator()<false>() : expand.template operator()<true>()) break;
		}
		if (!forward_work || !reverse_work) break;
		std::copy_n(g.start.begin(), g.n, iter.get());
		if (stack.capacity() < std::size_t(left - right)) stack.reserve(left - right);
		stack.push_back({t, -1, Cap(limit - total), Cap(0)});
		while (!stack.empty()) {
			auto& frame = stack.back();
			int v = frame.v;
			if (frame.sent == frame.limit || iter[v] == g.start[v + 1]) {
				Cap sent = frame.sent;
				if (sent < frame.limit) level[v] = 0;
				int id = frame.incoming;
				stack.pop_back();
				if (stack.empty()) { total += sent; break; }
				auto& parent = stack.back();
				if (sent) {
					g.arcs[id].cap += sent, g.arcs[id ^ 1].cap -= sent;
					parent.sent += sent;
				}
				if (parent.sent < parent.limit) ++iter[parent.v];
			} else {
				const int target = level[v] == right ? left : level[v] - 1, end = g.start[v + 1];
				int& j = iter[v];
				for (; j < end; ++j) {
					int id = g.order[j], u = g.arcs[id].to;
					if (level[u] != target || !g.arcs[id ^ 1].cap || !allow(id ^ 1)) continue;
					Cap amount = std::min<Cap>(frame.limit - frame.sent, g.arcs[id ^ 1].cap);
					if (u != s) {
						stack.push_back({u, id, amount, Cap(0)});
						break;
					}
					g.arcs[id].cap += amount, g.arcs[id ^ 1].cap -= amount;
					frame.sent += amount;
					if (frame.sent == frame.limit) break;
				}
			}
		}
		if constexpr (Single) break;
		++phases;
	}
	return total;
}
}

#endif
