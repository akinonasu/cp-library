#ifndef MAX_FLOW_HPP
#define MAX_FLOW_HPP

#include "../components/flow_graph.hpp"
#include "../components/push_relabel.hpp"
#include <cstdint>
#include <memory>
#include <type_traits>

template<class Cap = std::int64_t> class MaxFlow {
	static_assert(std::is_integral_v<Cap> && !std::is_same_v<Cap, bool> && sizeof(Cap) <= 8);
	template<class> friend class MaxFlowLowerBound;
	template<class> friend class ProjectSelection;
	flow_detail::Graph<Cap> graph_;
	void vertex([[maybe_unused]] int v) const { assert(0 <= v && v < graph_.n); }
	int index(int i) const { assert(0 <= i && std::size_t(i) < graph_.arcs.size() / 2); return 2 * i; }

	[[gnu::noinline]] Cap augment(int s, int t, Cap limit) {
		auto& g = graph_;
		std::vector<int> parent(g.n, -1);
		auto stack = std::make_unique_for_overwrite<int[]>(g.n);
		Cap sent = 0;
		while (sent < limit) {
			if (sent) std::fill(parent.begin(), parent.end(), -1);
			int count = 1;
			stack[0] = s, parent[s] = -2;
			while (count && parent[t] < 0) {
				int v = stack[--count];
				for (int j = g.start[v]; j < g.start[v + 1]; ++j) {
					int id = g.order[j];
					const auto& e = g.arcs[id];
					if (parent[e.to] != -1 || !e.cap) continue;
					parent[e.to] = id;
					if (e.to == t) break;
					stack[count++] = e.to;
				}
			}
			if (parent[t] < 0) break;
			Cap amount = limit - sent;
			for (int v = t; v != s; v = g.arcs[parent[v] ^ 1].to) amount = std::min(amount, g.arcs[parent[v]].cap);
			for (int v = t; v != s; v = g.arcs[parent[v] ^ 1].to) {
				g.arcs[parent[v]].cap -= amount;
				g.arcs[parent[v] ^ 1].cap += amount;
			}
			sent += amount;
		}
		return sent;
	}

  public:
	using capacity_type = Cap;
	struct Edge { int from, to; Cap cap, flow; };
	explicit MaxFlow(int n = 0) : graph_(n) {}
	int size() const { return graph_.n; }
	int edge_count() const { return int(graph_.arcs.size() / 2); }
	void reserve(std::size_t m) { graph_.reserve(m); }
	int add_edge(int from, int to, Cap cap) { return graph_.add_edge(from, to, cap); }
	Edge get_edge(int i) const {
		int j = index(i);
		const auto& a = graph_.arcs[j];
		const auto& b = graph_.arcs[j ^ 1];
		return {b.to, a.to, Cap(a.cap + b.cap), b.cap};
	}
	std::vector<Edge> edges() const {
		std::vector<Edge> result;
		result.reserve(edge_count());
		for (int i = 0; i < edge_count(); ++i) result.push_back(get_edge(i));
		return result;
	}
	void change_edge(int i, Cap cap, Cap flow) {
		assert(0 <= flow && flow <= cap);
		int j = index(i);
		graph_.arcs[j].cap = cap - flow, graph_.arcs[j ^ 1].cap = flow;
	}
	void reset_flow() { graph_.reset_flow(); }
	Cap flow(int s, int t) {
		return flow(s, t, std::numeric_limits<Cap>::max());
	}
	Cap flow(int s, int t, Cap limit) {
		vertex(s), vertex(t);
		assert(s != t && limit >= 0);
		if (!limit || graph_.arcs.empty()) return Cap(0);
		graph_.build();
		auto degree = [&](int v) { return graph_.start[v + 1] - graph_.start[v]; };
		auto bound = [&](int v, int direction, __uint128_t need) {
			__uint128_t sum = 0;
			for (int j = graph_.start[v]; j < graph_.start[v + 1]; ++j) {
				sum += graph_.arcs[graph_.order[j] ^ direction].cap;
				if (sum > need) break;
			}
			return sum;
		};
		auto all = [](int) { return true; };
		bool resume = false;
		const bool dense = degree(s) >= graph_.n / 3;
		const bool sparse = degree(s) <= 8 && degree(t) <= 8;
		if (sparse) {
			const auto upper = std::min(bound(s, 0, limit), bound(t, 1, limit));
			if (upper < static_cast<__uint128_t>(limit)) limit = Cap(upper);
			if (limit <= 4) return limit ? augment(s, t, limit) : Cap(0);
		}
		const int depth_limit = sparse ? std::numeric_limits<int>::max() : degree(t) >= graph_.n / 3 ? 4 : 24;
		Cap sent = flow_detail::dinic(graph_, s, t, limit, all, dense ? nullptr : &resume, depth_limit);
		if (!resume) return sent;
		const Cap remaining = limit - sent;
		if (remaining <= 4) return sent + augment(s, t, remaining);
		const __uint128_t need = remaining;
		if (bound(s, 0, need) <= need || bound(t, 1, need) <= need) {
			if (!sent) {
				for (int v = 0; v < graph_.n; ++v) {
					auto first = graph_.order.begin() + graph_.start[v], last = graph_.order.begin() + graph_.start[v + 1];
					if (first != last && (*first & 1) && !(last[-1] & 1))
						std::partition(first, last, [](int i) { return !(i & 1); });
				}
			}
			return sent + flow_detail::push_relabel(graph_, s, t);
		}
		return sent + flow_detail::dinic(graph_, s, t, remaining, all);
	}
	std::vector<bool> min_cut(int s) {
		vertex(s);
		graph_.build();
		std::vector<bool> visited(graph_.n);
		std::vector<int> queue{ s };
		visited[s] = true;
		for (std::size_t head = 0; head < queue.size(); ++head) {
			int v = queue[head];
			for (int i = graph_.start[v]; i < graph_.start[v + 1]; ++i) {
				const auto& e = graph_.arcs[graph_.order[i]];
				if (e.cap && !visited[e.to]) visited[e.to] = true, queue.push_back(e.to);
			}
		}
		return visited;
	}
};

#endif
