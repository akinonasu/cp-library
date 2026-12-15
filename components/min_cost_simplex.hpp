#ifndef MIN_COST_SIMPLEX_HPP
#define MIN_COST_SIMPLEX_HPP

#include "flow_graph.hpp"
#include <cmath>
#include <cstdint>
#include <optional>
#include <type_traits>
#include <utility>

template<class, class, class> class MinCostBFlow;

namespace flow_detail {
template<class Cap, class Price = __int128_t> class NetworkSimplex {
	using Cost = Price;
	struct Edge { int to; Cap cap; Cost cost; };
	struct Parent { int vertex, edge; Cap up, down; };
	int n;
	std::vector<Edge> edges;
	std::vector<Cost> potential;
	std::uint64_t budget;
	bool consume(std::uint64_t amount) {
		if (amount > budget) return false;
		budget -= amount;
		return true;
	}
	Cap initial_cutoff(Cap supply, int original_edge_count) const {
		const Cap cutoff = supply / 64;
		if (!cutoff) return 0;
		int small = 0, comparable = 0;
		for (int i = 0; i < original_edge_count; i += 2) {
			const Cap cap = std::max(edges[i].cap, edges[i + 1].cap);
			small += cap > 0 && cap <= cutoff;
			comparable += cap >= supply / 2 && cap / 2 <= supply;
		}
		return small && comparable >= n ? cutoff : Cap(0);
	}
	bool solve(const __int128_t *balance = nullptr, Cost artificial_cost = 1) {
		const int original_edge_count = int(edges.size());
		potential.assign(n + 1, Cost(0));

		std::vector<Parent> parent(n);
		edges.reserve(original_edge_count + 2 * n);
		int terminals = 0;
		Cap supply = 0;

		for (int vertex = 0; vertex < n; ++vertex) {
			__int128_t b = balance ? balance[vertex] : 0;
			if (b < -__int128_t(std::numeric_limits<Cap>::max()) || b > __int128_t(std::numeric_limits<Cap>::max())) return false;
			terminals += b != 0;
			if (b > 0) supply = Cap(b);
			Cost price = b < 0 ? -artificial_cost : artificial_cost;
			edges.push_back(Edge{n, 0, price});
			edges.push_back(Edge{vertex, 0, -price});
			potential[vertex] = -price;
			parent[vertex] = Parent{n, int(edges.size()) - 2, Cap(b < 0 ? -b : 0), Cap(b > 0 ? b : 0)};
		}

		std::vector<int> depth(n + 1, 1);
		depth[n] = 0;
		std::vector<int> next(n + 1), previous(n + 1);
		auto connect = [&](int first, int second) {
			next[first] = second;
			previous[second] = first;
		};
		for (int v = 0; v < n; ++v) connect(v, v + 1);
		connect(n, 0);

		auto push_flow = [&](int entering_edge, Cost cycle_cost) {
			const int first = edges[entering_edge ^ 1].to;
			const int second = edges[entering_edge].to;
			Cap amount = edges[entering_edge].cap;
			bool leave_first_side = true;
			int leaving_vertex = second;

			int first_ancestor = first;
			int second_ancestor = second;
			auto move_first_up = [&] {
				if (parent[first_ancestor].down < amount) {
					amount = parent[first_ancestor].down;
					leaving_vertex = first_ancestor;
					leave_first_side = true;
				}
				first_ancestor = parent[first_ancestor].vertex;
			};
			auto move_second_up = [&] {
				if (parent[second_ancestor].up <= amount) {
					amount = parent[second_ancestor].up;
					leaving_vertex = second_ancestor;
					leave_first_side = false;
				}
				second_ancestor = parent[second_ancestor].vertex;
			};
			if (depth[first_ancestor] >= depth[second_ancestor]) {
				int difference = depth[first_ancestor] - depth[second_ancestor];
				for (int i = 0; i < difference; ++i) move_first_up();
			} else {
				int difference = depth[second_ancestor] - depth[first_ancestor];
				for (int i = 0; i < difference; ++i) move_second_up();
			}
			while (first_ancestor != second_ancestor) {
				move_first_up(), move_second_up();
			}
			const int ancestor = first_ancestor;
			const int distance = depth[first] + depth[second] - 2 * depth[ancestor];
			std::uint64_t work = amount ? 2 * distance : distance;

			if (amount != Cap(0)) {
				int vertex = first;
				while (vertex != ancestor) {
					parent[vertex].up += amount;
					parent[vertex].down -= amount;
					vertex = parent[vertex].vertex;
				}
				vertex = second;
				while (vertex != ancestor) {
					parent[vertex].up -= amount;
					parent[vertex].down += amount;
					vertex = parent[vertex].vertex;
				}
			}

			int vertex = first;
			int new_parent = second;
			std::pair<Cap, Cap> parent_capacities{
				edges[entering_edge].cap - amount,
				edges[entering_edge ^ 1].cap + amount
			};
			Cost potential_difference = -cycle_cost;
			if (!leave_first_side) {
				std::swap(vertex, new_parent);
				std::swap(parent_capacities.first, parent_capacities.second);
				potential_difference = -potential_difference;
			}
			int parent_edge = entering_edge ^ (leave_first_side ? 0 : 1);

			while (new_parent != leaving_vertex) {
				const int old_depth = depth[vertex];
				const int delta = depth[new_parent] + 1 - old_depth;
				int tail = vertex;
				for (;;) {
					work += 2;
					depth[tail] += delta;
					potential[tail] += potential_difference;
					if (depth[next[tail]] <= old_depth) break;
					tail = next[tail];
				}
				connect(previous[vertex], next[tail]);
				connect(tail, next[new_parent]);
				connect(new_parent, vertex);

				std::swap(parent[vertex].edge, parent_edge);
				parent_edge ^= 1;
				std::swap(parent[vertex].up, parent_capacities.first);
				std::swap(parent[vertex].down, parent_capacities.second);
				std::swap(parent_capacities.first, parent_capacities.second);

				int old_parent = parent[vertex].vertex;
				parent[vertex].vertex = new_parent;
				new_parent = vertex;
				vertex = old_parent;
			}
			edges[parent_edge].cap = parent_capacities.first;
			edges[parent_edge ^ 1].cap = parent_capacities.second;
			return consume(work);
		};

		if (original_edge_count / 32 >= n && original_edge_count) {
			const int block = std::max(10, int(std::sqrt(double(original_edge_count / 2))));
			int edge = 0;
			for (;;) {
				Cost best = 0;
				int entering = -1;
				for (int scanned = 0; scanned < int(edges.size());) {
					const int count = std::min({block, (int(edges.size()) - edge) / 2, (int(edges.size()) - scanned) / 2});
					if (!consume(2 * count)) return false;
					const int end = edge + 2 * count;
					for (; edge < end; edge += 2) {
						const auto &f = edges[edge], &r = edges[edge + 1];
						const Cost cost = f.cost + potential[r.to] - potential[f.to];
						const int arc = edge + (cost > 0);
						const Cost reduced = edges[arc].cap ? std::min<Cost>(cost, -cost) : 0;
						if (reduced < best) best = reduced, entering = arc;
					}
					scanned += 2 * count;
					if (edge == int(edges.size())) edge = 0;
					if (entering >= 0) break;
				}
				if (entering < 0) break;
				if (!push_flow(entering, best)) return false;
			}
		} else {
			const int candidate_limit = std::max(
				int(0.2 * std::sqrt(double(original_edge_count))), 20
			);
			const int minor_limit = std::max(candidate_limit / 10, 12);
			constexpr int block = 8;
			std::vector<int> candidates(candidate_limit + block);
			Cap cutoff = terminals == 2 ? initial_cutoff(supply, original_edge_count) : Cap(0);
			int scan_limit = original_edge_count;
			int edge = 0;
			while (true) {
				int count = 0;
				for (int left = scan_limit; left && count < candidate_limit;) {
					const int scan = std::min({2 * block, left, scan_limit - edge});
					if (!consume(scan)) return false;
					left -= scan;
					for (int stop = edge + scan; edge < stop; edge += 2) {
						const Cost cost = edges[edge].cost + potential[edges[edge + 1].to] - potential[edges[edge].to];
						const int arc = edge + (cost > 0);
						candidates[count] = arc;
						count += (cost != 0) & (edges[arc].cap > cutoff);
					}
					if (edge == scan_limit) edge = 0;
					if (left || count) continue;
					if (cutoff) {
						cutoff = 0;
						left = scan_limit;
					} else if (balance && scan_limit < int(edges.size())) {
						edge = scan_limit;
						scan_limit = int(edges.size());
						left = scan_limit - edge;
					}
				}
				if (!count) break;
				for (int iteration = 0; iteration < minor_limit && count; ++iteration) {
					if (!consume(count)) return false;
					int used = 0, best = -1;
					Cost lowest = 0;
					for (int i = 0; i < count; ++i) {
						const int e = candidates[i];
						const Cost cost = edges[e].cost + potential[edges[e ^ 1].to] - potential[edges[e].to];
						if (cost < lowest) best = used, lowest = cost;
						candidates[used] = e;
						used += cost < 0;
					}
					if (best == -1) break;
					if (!push_flow(candidates[best], lowest)) return false;
					count = used - 1;
					candidates[best] = candidates[count];
				}
			}
		}

		for (int vertex = 0; vertex < n; ++vertex) {
			edges[parent[vertex].edge].cap = parent[vertex].up;
			edges[parent[vertex].edge ^ 1].cap = parent[vertex].down;
		}

		return true;
	}

	template<class, class, class> friend class ::MinCostBFlow;
	enum class Status { optimal, infeasible, stopped };
	template<class Input, class Result>
	Status try_circulation(const Input& input, std::vector<__int128_t> balance, Result& result,
		int s = -1, int t = -1, __int128_t lower = 0, __int128_t upper = 0) {
		using OutputCost = typename decltype(result.potential)::value_type;
		using Total = decltype(result.cost);
		__int128_t maximum = 0;
		for (const auto& e : input) {
			maximum = std::max(maximum, e.cost < 0 ? -__int128_t(e.cost) : __int128_t(e.cost));
			auto base = e.cost < 0 ? e.upper : e.lower;
			balance[e.from] -= base;
			balance[e.to] += base;
			edges.push_back({e.to, Cap(__int128_t(e.upper) - base), Cost(e.cost)});
			edges.push_back({e.from, Cap(__int128_t(base) - e.lower), Cost(-__int128_t(e.cost))});
		}
		if (s >= 0) {
			balance[s] += lower, balance[t] -= lower;
			if (lower < upper) {
				edges.push_back({s, Cap(upper - lower), 0});
				edges.push_back({t, 0, 0});
			}
		}
		const int artificial = int(edges.size());
		__int128_t penalty = maximum * n + 1;
		if (penalty > std::numeric_limits<Price>::max() / 8 || !solve(balance.data(), Price(penalty))) return Status::stopped;
		for (int v = 0; v < n; ++v)
			if (edges[artificial + 2 * v + (balance[v] >= 0)].cap) return Status::infeasible;
		for (int v = 0; v < n; ++v)
			if (potential[v] < std::numeric_limits<OutputCost>::min() || potential[v] > std::numeric_limits<OutputCost>::max()) return Status::stopped;
		result.potential.assign(potential.begin(), potential.begin() + n);
		result.flow.reserve(input.size() + (lower < upper));
		using Sum = CostSum<Total>;
		Sum sum = 0;
		for (std::size_t i = 0; i < input.size(); ++i) {
			auto value = __int128_t(input[i].lower) + edges[2 * i + 1].cap;
			result.flow.push_back(value);
			sum += Sum(value * input[i].cost);
		}
		if (lower < upper) result.flow.push_back(lower + edges[artificial - 1].cap);
		result.cost = Total(sum);
		return Status::optimal;
	}

public:
	NetworkSimplex(int vertices, int m, std::uint64_t budget) : n(vertices), budget(budget) {
		edges.reserve(2 * (std::size_t(n) + m));
	}
	template<class Input, class Result>
	bool circulation(const Input& input, std::vector<__int128_t> balance, Result& result) {
		return try_circulation(input, std::move(balance), result) == Status::optimal;
	}
	template<class Cost>
	NetworkSimplex(const Graph<Cap>& graph, const std::vector<Cost>& costs, int s, int t, Cap limit, std::uint64_t budget,
		__int128_t forcing_cost = -1)
		: n(graph.n), budget(budget) {
		edges.reserve(graph.arcs.size() + std::size_t(n) * 2 + 2);
		for (std::size_t i = 0; i < graph.arcs.size(); ++i)
			edges.push_back({graph.arcs[i].to, graph.arcs[i].cap, Price(costs[i])});
		if (forcing_cost < 0) {
			__int128_t maximum = 0;
			for (Cost cost : costs) maximum = std::max(maximum, cost < 0 ? -__int128_t(cost) : __int128_t(cost));
			forcing_cost = __int128_t(n) * maximum + 1;
		}
		edges.push_back({s, limit, Price(-forcing_cost)});
		edges.push_back({t, 0, Price(forcing_cost)});
	}
	template<class Cost, class Total>
	std::optional<std::pair<Cap, Total>> run(Graph<Cap>& graph, const std::vector<Cost>& costs) {
		if (!solve()) return std::nullopt;
		CostSum<Total> total = 0;
		for (std::size_t i = 0; i < graph.arcs.size(); i += 2) {
			total += CostSum<Total>((__int128_t(edges[i ^ 1].cap) - __int128_t(graph.arcs[i ^ 1].cap)) * __int128_t(costs[i]));
			graph.arcs[i].cap = edges[i].cap;
			graph.arcs[i ^ 1].cap = edges[i ^ 1].cap;
		}
		return std::pair<Cap, Total>{edges[graph.arcs.size() + 1].cap, Total(total)};
	}
};

template<class Cap, class Cost, class Total>
std::optional<std::pair<Cap, Total>> simplex_flow(Graph<Cap>& graph, const std::vector<Cost>& costs,
	int s, int t, Cap limit, std::uint64_t budget = 0) {
	if (graph.n > (std::numeric_limits<int>::max() - 2) / 2) return std::nullopt;
	if (graph.arcs.size() > std::size_t(std::numeric_limits<int>::max()) - std::size_t(graph.n) * 2 - 2) return std::nullopt;
	Cap upper = 0;
	for (int j = graph.start[s]; j < graph.start[s + 1]; ++j)
		upper += std::min<Cap>(limit - upper, graph.arcs[graph.order[j]].cap);
	if (!upper) return std::pair<Cap, Total>{0, 0};
	if (!budget) budget = std::max<std::uint64_t>(10000, std::min<std::uint64_t>(25000000, std::uint64_t(graph.n) * graph.arcs.size()) * 4);
	if (budget <= graph.arcs.size()) return std::nullopt;
	__int128_t maximum = 0;
	for (std::size_t i = 0; i < costs.size(); i += 2)
		maximum = std::max(maximum, costs[i] < 0 ? -__int128_t(costs[i]) : __int128_t(costs[i]));
	__int128_t forcing_cost = __int128_t(graph.n) * maximum + 1;
	if (forcing_cost <= std::numeric_limits<std::int64_t>::max() / 5)
		return NetworkSimplex<Cap, std::int64_t>(graph, costs, s, t, upper, budget, forcing_cost).template run<Cost, Total>(graph, costs);
	return NetworkSimplex<Cap>(graph, costs, s, t, upper, budget, forcing_cost).template run<Cost, Total>(graph, costs);
}
}

#endif
