#line 1 "test/min_cost_b_flow.test.cpp"
#define PROBLEM "https://judge.yosupo.jp/problem/min_cost_b_flow"
#line 1 "flow/min_cost_b_flow.hpp"



#line 1 "flow/min_cost_flow.hpp"



#line 1 "components/flow_graph.hpp"



#include <algorithm>
#line 1 "components/assert.hpp"



#include <cassert>
#ifndef assert
// oj-bundle may omit a repeated <cassert>.
#include <assert.h>
#endif


#line 6 "components/flow_graph.hpp"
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


#line 1 "components/min_cost_circulation.hpp"



#line 1 "components/d_ary_heap.hpp"



#line 7 "components/d_ary_heap.hpp"
#include <functional>
#include <utility>
#line 10 "components/d_ary_heap.hpp"

template <class T, class Compare = std::less<T>, std::size_t D = 2>
class DaryHeap {
	static_assert(D >= 2);
	std::vector<T> data;
	[[no_unique_address]] Compare compare{};
	void up(std::size_t i, T value) {
		while (i) {
			std::size_t p = (i - 1) / D;
			if (!compare(data[p], value)) break;
			data[i] = std::move(data[p]);
			i = p;
		}
		data[i] = std::move(value);
	}
	void down(std::size_t i, T value) {
		std::size_t n = data.size();
		while (i < n / D + (n % D > 1)) {
			std::size_t best = i * D + 1, end = n;
			if constexpr (D <= std::size_t(-1) / 2) end = std::min(best + D, n);
			for (std::size_t j = best + 1; j < end; ++j)
				if (compare(data[best], data[j])) best = j;
			if (!compare(value, data[best])) break;
			data[i] = std::move(data[best]);
			i = best;
		}
		data[i] = std::move(value);
	}

  public:
	DaryHeap() = default;
	explicit DaryHeap(Compare compare) : compare(std::move(compare)) {}
	explicit DaryHeap(std::vector<T> values, Compare compare = {}) : data(std::move(values)), compare(std::move(compare)) {
		for (std::size_t i = data.size() / D + (data.size() % D > 1); i--;) down(i, std::move(data[i]));
	}
	bool empty() const { return data.empty(); }
	std::size_t size() const { return data.size(); }
	void reserve(std::size_t n) { data.reserve(n); }
	void clear() { data.clear(); }
	const std::vector<T> &values() const { return data; }
	decltype(auto) top() const {
		assert(!empty());
		return data.front();
	}
	void push(T value) {
		data.push_back(std::move(value));
		up(data.size() - 1, std::move(data.back()));
	}
	T replace_top(T value) {
		assert(!empty());
		T result = std::move(data.front());
		down(0, std::move(value));
		return result;
	}
	T push_pop(T value) {
		if (empty() || !compare(value, data.front())) return value;
		return replace_top(std::move(value));
	}
	T pop_value() {
		assert(!empty());
		T result = std::move(data.front());
		if (data.size() == 1) data.pop_back();
		else {
			T value = std::move(data.back());
			data.pop_back();
			down(0, std::move(value));
		}
		return result;
	}
	void pop() { pop_value(); }
	void swap(DaryHeap &other) noexcept(noexcept(std::swap(compare, other.compare))) {
		data.swap(other.data);
		std::swap(compare, other.compare);
	}
};


#line 6 "components/min_cost_circulation.hpp"
#include <bit>
#include <cmath>
#include <cstdint>
#line 12 "components/min_cost_circulation.hpp"

namespace flow_detail {
template<class Cost> Cost reduced_cost(Cost cost, Cost from, Cost to) {
	if constexpr (std::is_floating_point_v<Cost>) {
		Cost reduced = cost + (from - to);
		if (reduced < 0 && -reduced <= 8 * std::numeric_limits<Cost>::epsilon() *
			std::max({std::abs(cost), std::abs(from), std::abs(to)})) return 0;
		return reduced;
	} else return cost + from - to;
}

template<class Cap, class Cost, class Total>
std::pair<Cap, Total> scaling_flow(Graph<Cap>& graph, const std::vector<Cost>& costs, int s, int t, Cap limit) {
	constexpr bool fractional = std::is_floating_point_v<Cost>;
	using Wide = std::conditional_t<fractional, long double, __int128_t>;
	using State = std::pair<Wide, int>;
	using Unsigned = std::make_unsigned_t<Cap>;
	Cap upper = 0;
	for (int j = graph.start[s]; j < graph.start[s + 1]; ++j) upper += std::min<Cap>(limit - upper, graph.arcs[graph.order[j]].cap);
	limit = upper;
	if (!limit) return {Cap(0), Total(0)};
	Graph<Cap> work = graph;
	std::vector<Cap> capacity;
	capacity.reserve(work.arcs.size() + 2);
	Unsigned maximum = 0;
	for (auto& e : work.arcs) capacity.push_back(e.cap), maximum = std::max(maximum, Unsigned(e.cap)), e.cap = 0;
	std::vector<Wide> cost(costs.begin(), costs.end());
	Wide largest = 0;
	for (Cost c : costs) largest = std::max(largest, c < 0 ? -Wide(c) : Wide(c));
	work.add_edge(t, s, 0);
	capacity.push_back(limit), capacity.push_back(0);
	if constexpr (fractional) cost.push_back(largest ? -Wide(graph.n) * largest : Wide(-1));
	else cost.push_back(-Wide(graph.n) * largest - 1);
	cost.push_back(-cost.back());
	maximum = std::max(maximum, Unsigned(limit));
	work.build();
	int n = graph.n;
	std::vector<Wide> potential(n), distance(n);
	std::vector<std::int64_t> excess(n);
	std::vector<int> parent(n), settled, zero;
	std::vector<unsigned char> visited(n);
	DaryHeap<State, std::greater<State>, 4> heap;
	heap.reserve(work.arcs.size());
	settled.reserve(n), zero.reserve(n);
	constexpr Wide inf = fractional ? std::numeric_limits<Wide>::infinity() : std::numeric_limits<Wide>::max();
	for (int bit = int(std::bit_width(maximum)); bit--;) {
		for (std::size_t i = 0; i < capacity.size(); ++i) work.arcs[i].cap = work.arcs[i].cap * 2 + ((Unsigned(capacity[i]) >> bit) & 1);
		std::fill(excess.begin(), excess.end(), 0);
		for (int i = 0; i < int(work.arcs.size()); ++i) {
			auto& e = work.arcs[i];
			int from = work.arcs[i ^ 1].to;
			if (e.cap && (!fractional || e.cap == 1) && reduced_cost(cost[i], potential[from], potential[e.to]) < 0) {
				auto amount = e.cap;
				assert(amount == 1);
				e.cap = 0, work.arcs[i ^ 1].cap += amount;
				--excess[from], ++excess[e.to];
			}
		}
		for (int source = 0; source < n; ++source) while (excess[source] > 0) {
			std::fill(distance.begin(), distance.end(), inf);
			std::fill(visited.begin(), visited.end(), 0);
			heap.clear(), settled.clear(), zero.clear();
			distance[source] = 0;
			zero.push_back(source);
			int target = -1;
			while (!zero.empty() || !heap.empty()) {
				int v;
				if (!zero.empty()) v = zero.back(), zero.pop_back();
				else {
					auto [d, u] = heap.pop_value();
					if (distance[u] != d) continue;
					v = u;
				}
				if (visited[v]) continue;
				visited[v] = 1, settled.push_back(v);
				if (excess[v] < 0) { target = v; break; }
				for (int j = work.start[v]; j < work.start[v + 1]; ++j) {
					int i = work.order[j];
					const auto& e = work.arcs[i];
					if (!e.cap || visited[e.to]) continue;
					Wide reduced = reduced_cost(cost[i], potential[v], potential[e.to]);
					if constexpr (fractional) reduced = std::max(Wide(0), reduced);
					else assert(reduced >= 0);
					Wide next = distance[v] + reduced;
					if (next >= distance[e.to]) continue;
					distance[e.to] = next, parent[e.to] = i;
					if (!reduced) zero.push_back(e.to);
					else heap.push({next, e.to});
				}
			}
			assert(target >= 0);
			for (int v : settled) potential[v] -= distance[target] - distance[v];
			std::int64_t amount = std::min(excess[source], -excess[target]);
			for (int v = target; v != source; v = work.arcs[parent[v] ^ 1].to) {
				auto cap = work.arcs[parent[v]].cap;
				if (Unsigned(cap) < std::uint64_t(amount)) amount = std::int64_t(cap);
			}
			for (int v = target; v != source; v = work.arcs[parent[v] ^ 1].to) {
				int i = parent[v];
				work.arcs[i].cap -= Cap(amount), work.arcs[i ^ 1].cap += Cap(amount);
			}
			excess[source] -= amount, excess[target] += amount;
		}
	}
	CostSum<Total> total = 0;
	for (std::size_t i = 0; i < graph.arcs.size(); ++i) {
		if (!(i & 1)) {
			if constexpr (fractional)
				total += Total(__int128_t(work.arcs[i ^ 1].cap) - __int128_t(graph.arcs[i ^ 1].cap)) * Total(costs[i]);
			else total += CostSum<Total>((Wide(graph.arcs[i].cap) - Wide(work.arcs[i].cap)) * Wide(costs[i]));
		}
		graph.arcs[i].cap = work.arcs[i].cap;
	}
	return {work.arcs.back().cap, Total(total)};
}
}


#line 1 "components/min_cost_simplex.hpp"



#line 7 "components/min_cost_simplex.hpp"
#include <optional>
#line 10 "components/min_cost_simplex.hpp"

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


#line 1 "components/RadixHeap.hpp"



#line 13 "components/RadixHeap.hpp"

template <class Key = std::uint64_t, class T = int>
class RadixHeap {
	static_assert(std::is_integral_v<Key> && !std::is_same_v<Key, bool> && sizeof(Key) <= 8);
	using U = std::make_unsigned_t<Key>;
	using State = std::pair<Key, T>;
	std::vector<State> bucket[std::numeric_limits<U>::digits + 1];
	Key lower;
	std::size_t count = 0;
	int index(Key key) const { return std::bit_width(U(U(key) ^ U(lower))); }
	void refill() {
		assert(count);
		if (!bucket[0].empty()) return;
		int i = 1;
		while (bucket[i].empty()) ++i;
		lower = bucket[i][0].first;
		for (const auto &s : bucket[i]) lower = std::min(lower, s.first);
		for (auto &s : bucket[i]) bucket[index(s.first)].push_back(std::move(s));
		bucket[i].clear();
	}

  public:
	explicit RadixHeap(Key minimum = 0) : lower(minimum) {}
	RadixHeap(const RadixHeap &) = default;
	RadixHeap &operator=(const RadixHeap &) = default;
	RadixHeap(RadixHeap &&other) noexcept : lower(other.lower), count(std::exchange(other.count, 0)) {
		for (int i = 0; i <= std::numeric_limits<U>::digits; ++i) bucket[i] = std::move(other.bucket[i]);
	}
	RadixHeap &operator=(RadixHeap &&other) noexcept {
		if (this != &other) {
			lower = other.lower;
			count = std::exchange(other.count, 0);
			for (int i = 0; i <= std::numeric_limits<U>::digits; ++i) bucket[i] = std::move(other.bucket[i]);
		}
		return *this;
	}

	bool empty() const { return count == 0; }
	std::size_t size() const { return count; }
	Key last() const { return lower; }
	void clear(Key minimum = 0) {
		for (auto &b : bucket) b.clear();
		lower = minimum;
		count = 0;
	}
	void push(State s) {
		assert(s.first >= lower);
		bucket[index(s.first)].push_back(std::move(s));
		++count;
	}
	const State &top() {
		refill();
		return bucket[0].back();
	}
	void pop() {
		refill();
		bucket[0].pop_back();
		--count;
	}
	State pop_value() {
		refill();
		State s = std::move(bucket[0].back());
		bucket[0].pop_back();
		--count;
		return s;
	}
};


#line 12 "flow/min_cost_flow.hpp"

template<class Cap = std::int64_t, class Cost = std::int64_t,
	class Total = std::conditional_t<std::is_floating_point_v<Cost>, Cost, __int128_t>>
class MinCostFlow {
	static constexpr bool fractional = std::is_floating_point_v<Cost>;
	static_assert(std::is_integral_v<Cap> && !std::is_same_v<Cap, bool> && sizeof(Cap) <= 8);
	static_assert(fractional || (std::is_integral_v<Cost> && std::is_signed_v<Cost> && sizeof(Cost) <= 8));
	static_assert(fractional ? std::is_floating_point_v<Total> : std::numeric_limits<Total>::is_integer && std::numeric_limits<Total>::is_signed);
	using Distance = std::conditional_t<fractional, long double, Cost>;
	using Accumulator = std::conditional_t<fractional, long double, Total>;
	using Sum = flow_detail::CostSum<Accumulator>;
	struct Empty {};
	flow_detail::Graph<Cap> graph_;
	std::vector<Cost> cost_;
	std::vector<Distance> potential_;
	[[no_unique_address]] std::conditional_t<std::is_same_v<Cost, Distance>, Empty, std::vector<Cost>> public_potential_;
	bool valid_ = false, zero_flow_ = true, has_negative_ = false, unit_ = true;
	int path_start_ = -1, path_end_ = -1;
	void vertex([[maybe_unused]] int v) const { assert(0 <= v && v < graph_.n); }
	int index(int i) const { assert(0 <= i && std::size_t(i) < graph_.arcs.size() / 2); return 2 * i; }
	bool relax(int from, int to, int i) {
		Distance next = potential_[from] + cost_[i];
		if constexpr (fractional) {
			if (flow_detail::reduced_cost(Distance(cost_[i]), potential_[from], potential_[to]) >= 0) return false;
		} else if (next >= potential_[to]) return false;
		potential_[to] = next;
		return true;
	}
	int next_arc(int i, int v) const {
		int j = graph_.start[v];
		return graph_.order[j] == (i ^ 1) ? graph_.order[j + 1] : graph_.order[j];
	}
	void relax_paths(int s, int t) {
		auto& g = graph_;
		for (int j = g.start[s]; j < g.start[s + 1]; ++j) {
			int i = g.order[j], u = s;
			for (;;) {
				int v = g.arcs[i].to;
				if (g.arcs[i].cap) {
					__int128_t next = __int128_t(potential_[u]) + cost_[i];
					assert(next >= std::numeric_limits<Cost>::lowest());
					if (next < potential_[v]) potential_[v] = Cost(next);
				}
				if (v == t) break;
				i = next_arc(i, v), u = v;
			}
		}
	}
	void initialize() {
		if (valid_) return;
		auto& g = graph_;
		potential_.assign(g.n, Distance(0));
		if (zero_flow_ && !has_negative_) { valid_ = true; return; }
		if constexpr (!fractional) {
			if (path_start_ != -1) {
				for (int i = 0; i < 2; ++i) {
					relax_paths(path_start_, path_end_);
					relax_paths(path_end_, path_start_);
				}
				path_start_ = -1;
				valid_ = true;
				return;
			}
		}
		int step = zero_flow_ ? 2 : 1;
		auto scan = [&] {
			bool changed = false;
			for (int i = 0; i < int(cost_.size()); i += step)
				if (g.arcs[i].cap) changed |= relax(g.arcs[i ^ 1].to, g.arcs[i].to, i);
			return changed;
		};
		const bool dense = !fractional && zero_flow_ && cost_.size() / 16 >= std::size_t(g.n);
		for (int pass = 0; pass < (dense ? 4 : 2); ++pass)
			if (!scan()) { valid_ = true; return; }
		g.build();
		std::vector<int> degree(g.n), queue;
		queue.reserve(g.n);
		if (dense) {
			auto push = [&](int v) {
				if (!degree[v]) queue.push_back(v), degree[v] = 1;
			};
			for (int i = 0; i < int(cost_.size()); i += 2)
				if (g.arcs[i].cap && relax(g.arcs[i ^ 1].to, g.arcs[i].to, i)) push(g.arcs[i].to);
			std::size_t work = 0;
			while (!queue.empty()) {
				int v = queue.back();
				if ((work += g.start[v + 1] - g.start[v]) > g.arcs.size()) break;
				queue.pop_back(), degree[v] = 0;
				for (int j = g.start[v]; j < g.start[v + 1]; ++j) {
					int i = g.order[j], to = g.arcs[i].to;
					if (g.arcs[i].cap && relax(v, to, i)) push(to);
				}
			}
			if (queue.empty()) { valid_ = true; return; }
			std::fill(degree.begin(), degree.end(), 0);
			queue.clear();
		}
		auto peel = [&](bool negative_only) {
			for (int i = 0; i < int(cost_.size()); i += step)
				if (g.arcs[i].cap && (!negative_only || cost_[i] < 0)) ++degree[g.arcs[i].to];
			for (int v = 0; v < g.n; ++v) if (!degree[v]) queue.push_back(v);
			for (std::size_t head = 0; head < queue.size(); ++head) {
				int v = queue[head];
				for (int j = g.start[v]; j < g.start[v + 1]; ++j) {
					int i = g.order[j], to = g.arcs[i].to;
					if (!g.arcs[i].cap || (negative_only && cost_[i] >= 0)) continue;
					relax(v, to, i);
					if (!--degree[to]) queue.push_back(to);
				}
			}
		};
		peel(false);
		int remaining = g.n - int(queue.size());
		bool changed = false;
		for (int round = 0; round < remaining; ++round) {
			if (round == 32) {
				std::fill(degree.begin(), degree.end(), 0);
				queue.clear();
				peel(true);
			}
			changed = scan();
			if (!changed) break;
		}
		assert(!changed);
		valid_ = true;
	}
	bool sparse() const { return graph_.arcs.size() < std::size_t(graph_.n) / 8; }
	static void accumulate(Accumulator& total, Cap amount, Distance price) {
		total = Accumulator(Sum(total) + Sum(amount) * Sum(price));
	}
	template<class Report>
	std::optional<std::pair<Cap, Accumulator>> independent_paths(int s, int t, Cap limit, Report report) {
		auto& g = graph_;
		const int count = g.start[s + 1] - g.start[s];
		if (count != g.start[t + 1] - g.start[t]) return std::nullopt;
		struct Path { Cost price; Cap cap; int first; };
		std::vector<Path> paths;
		paths.reserve(count);
		int seen = 0;
		for (int j = g.start[s]; j < g.start[s + 1]; ++j) {
			int first = g.order[j], i = first;
			Cap cap = g.arcs[i].cap;
			__int128_t price = 0;
			for (;;) {
				int v = g.arcs[i].to;
				if ((i & 1) || v == s) return std::nullopt;
				++seen;
				price += cost_[i];
				cap = std::min(cap, g.arcs[i].cap);
				if (v == t) break;
				if (g.start[v + 1] - g.start[v] != 2) return std::nullopt;
				i = next_arc(i, v);
			}
			if (price > std::numeric_limits<Cost>::max() || price < std::numeric_limits<Cost>::lowest()) return std::nullopt;
			if (cap) paths.push_back({Cost(price), cap, first});
		}
		if (seen != edge_count()) return std::nullopt;
		auto cmp = [](const Path& a, const Path& b) { return a.price > b.price; };
		const bool heap = !std::is_sorted(paths.begin(), paths.end(), cmp);
		if (heap) std::make_heap(paths.begin(), paths.end(), cmp);
		if (!paths.empty()) path_start_ = s, path_end_ = t;
		Cap sent = 0;
		Accumulator total = 0;
		while (sent < limit && !paths.empty()) {
			if (heap) std::pop_heap(paths.begin(), paths.end(), cmp);
			auto [price, cap, i] = paths.back();
			paths.pop_back();
			Cap amount = std::min(Cap(limit - sent), cap);
			for (;;) {
				g.arcs[i].cap -= amount, g.arcs[i ^ 1].cap += amount;
				int v = g.arcs[i].to;
				if (v == t) break;
				i = next_arc(i, v);
			}
			zero_flow_ = valid_ = false;
			sent += amount;
			accumulate(total, amount, price);
			report(sent, total, price);
		}
		return std::pair{sent, total};
	}
	template<class Report> std::pair<Cap, Accumulator> run(int s, int t, Cap limit, Report report, int& rounds) {
		vertex(s), vertex(t);
		assert(s != t && limit >= 0);
		if (!limit) return {0, 0};
		auto& g = graph_;
		g.build();
		if constexpr (!fractional) {
			if (zero_flow_) {
				if (auto result = independent_paths(s, t, limit, report)) return *result;
			}
		}
		initialize();
		constexpr Distance inf = fractional ? std::numeric_limits<Distance>::infinity() : std::numeric_limits<Distance>::max();
		std::vector<Distance> distance(g.n, inf);
		const bool reset_edges = sparse();
		std::vector<int> parent(g.n), zero, settled;
		zero.reserve(g.n), settled.reserve(g.n);
		using State = std::pair<Distance, int>;
		std::conditional_t<fractional, DaryHeap<State, std::greater<State>, 4>, RadixHeap<Cost>> heap;
		Cap sent = 0;
		Accumulator total = 0;
		Distance last_price = 0;
		int streak = 0, batches = 0;
		while (sent < limit && rounds != 0) {
			if (sent && reset_edges) {
				for (const auto& e : g.arcs) distance[e.to] = inf;
			} else if (sent) std::fill(distance.begin(), distance.end(), inf);
			zero.clear(), settled.clear(), heap.clear();
			distance[s] = 0;
			zero.push_back(s);
			while (!zero.empty() || !heap.empty()) {
				int v;
				if (!zero.empty()) v = zero.back(), zero.pop_back();
				else {
					auto [d, u] = heap.pop_value();
					if (d != distance[u]) continue;
					v = u;
				}
				Distance d = distance[v];
				settled.push_back(v);
				if (v == t) break;
				for (int j = g.start[v]; j < g.start[v + 1]; ++j) {
					int i = g.order[j];
					const auto& e = g.arcs[i];
					if (!e.cap) continue;
					Distance reduced = flow_detail::reduced_cost(Distance(cost_[i]), potential_[v], potential_[e.to]);
					if constexpr (fractional) {
						reduced = std::max(Distance(0), reduced);
						if (d + reduced >= distance[e.to]) continue;
					} else {
						assert(reduced >= 0);
						if (reduced >= distance[e.to] - d) continue;
					}
					Distance next = d + reduced;
					distance[e.to] = next, parent[e.to] = i;
					if (!reduced) zero.push_back(e.to);
					else heap.push({next, e.to});
				}
			}
			Distance best = distance[t];
			if (best == inf) break;
			if (best) for (int v : settled) potential_[v] -= best - distance[v];
			Cap amount = limit - sent;
			for (int v = t; v != s; v = g.arcs[parent[v] ^ 1].to) amount = std::min(amount, g.arcs[parent[v]].cap);
			zero_flow_ = false;
			Distance price = 0;
			for (int v = t; v != s; v = g.arcs[parent[v] ^ 1].to) {
				int i = parent[v];
				g.arcs[i].cap -= amount, g.arcs[i ^ 1].cap += amount;
				if constexpr (fractional) price += cost_[i];
			}
			if constexpr (!fractional) {
				price = potential_[t] - potential_[s];
				streak = price == last_price ? streak + 1 : 1;
				last_price = price;
				if (streak == 4 && (rounds < 0 || batches < 2) && amount < limit - sent) {
					auto tight = [&](int i) {
						return __int128_t(cost_[i]) + potential_[g.arcs[i ^ 1].to] == potential_[g.arcs[i].to];
					};
					amount += flow_detail::dinic<true>(g, s, t, Cap(limit - sent - amount), tight);
					if (rounds > 0) ++batches;
					streak = 0;
				}
			}
			sent += amount;
			accumulate(total, amount, price);
			report(sent, total, price);
			if (rounds > 0) --rounds;
		}
		return {sent, total};
	}

  public:
	using capacity_type = Cap;
	using cost_type = Cost;
	using total_type = Total;
	struct Edge { int from, to; Cap cap, flow; Cost cost; };
	explicit MinCostFlow(int n = 0) : graph_(n) {}
	int size() const { return graph_.n; }
	int edge_count() const { return int(cost_.size() / 2); }
	void reserve(std::size_t m) { graph_.reserve(m); cost_.reserve(2 * m); }
	int add_edge(int from, int to, Cap cap, Cost cost) {
		if constexpr (fractional) assert(std::isfinite(cost));
		else assert(cost > std::numeric_limits<Cost>::min());
		int id = graph_.add_edge(from, to, cap);
		path_start_ = -1;
		cost_.push_back(cost), cost_.push_back(-cost);
		unit_ &= cap <= 1;
		has_negative_ |= cap && cost < 0;
		if (!zero_flow_) valid_ = false;
		else if (valid_ && cap) {
			if constexpr (fractional) valid_ = flow_detail::reduced_cost(Distance(cost), potential_[from], potential_[to]) >= 0;
			else {
				__int128_t next = __int128_t(cost) + potential_[from];
				valid_ = next >= std::numeric_limits<Cost>::lowest() && next <= std::numeric_limits<Cost>::max()
					&& next >= potential_[to] && next - potential_[to] <= std::numeric_limits<Cost>::max();
			}
		}
		return id;
	}
	Edge get_edge(int i) const {
		int j = index(i);
		const auto& a = graph_.arcs[j];
		const auto& b = graph_.arcs[j ^ 1];
		return {b.to, a.to, Cap(a.cap + b.cap), b.cap, cost_[j]};
	}
	std::vector<Edge> edges() const {
		std::vector<Edge> result;
		result.reserve(edge_count());
		for (int i = 0; i < edge_count(); ++i) result.push_back(get_edge(i));
		return result;
	}
	void reset_flow() { graph_.reset_flow(); valid_ = false; zero_flow_ = true; path_start_ = -1; }
	const std::vector<Cost>& potentials() {
		initialize();
		if constexpr (std::is_same_v<Cost, Distance>) return potential_;
		else {
			public_potential_.assign(potential_.begin(), potential_.end());
			return public_potential_;
		}
	}
	std::pair<Cap, Total> flow(int s, int t, Cap limit = std::numeric_limits<Cap>::max()) {
		int budget = fractional ? 8 : 16;
		if constexpr (!fractional) {
			if (sparse()) budget = std::max(budget, edge_count());
			else if (std::uint64_t(limit) > std::uint64_t(budget) && graph_.arcs.size() / 32 >= std::size_t(graph_.n)) budget = unit_ ? 256 : 1;
		}
		auto result = run(s, t, limit, [](Cap, Accumulator, Distance) {}, budget);
		if (!budget && result.first < limit) {
			Cap remaining = limit - result.first;
			std::pair<Cap, Accumulator> extra;
			if constexpr (fractional) extra = flow_detail::scaling_flow<Cap, Cost, Accumulator>(graph_, cost_, s, t, remaining);
			else {
				auto simplex = flow_detail::simplex_flow<Cap, Cost, Total>(graph_, cost_, s, t, remaining);
				extra = simplex ? *simplex : flow_detail::scaling_flow<Cap, Cost, Total>(graph_, cost_, s, t, remaining);
			}
			result.first += extra.first;
			result.second = Accumulator(Sum(result.second) + Sum(extra.second));
			valid_ = false;
		}
		return result;
	}
	std::vector<std::pair<Cap, Total>> slope(int s, int t, Cap limit = std::numeric_limits<Cap>::max()) {
		std::vector<std::pair<Cap, Total>> result{{Cap(0), Total(0)}};
		Distance previous = 0;
		bool first = true;
		int rounds = -1;
		run(s, t, limit, [&](Cap sent, Accumulator total, Distance price) {
			if (!first && previous == price) result.pop_back();
			result.emplace_back(sent, total);
			previous = price, first = false;
		}, rounds);
		return result;
	}
};


#line 1 "components/flow_bounds.hpp"



#line 8 "components/flow_bounds.hpp"

namespace flow_detail {

template <class Cap>
struct CapacityBounds {
	static_assert(std::is_integral_v<Cap> && std::is_signed_v<Cap> && sizeof(Cap) <= 8);
	using Wide = __int128_t;
	using Residual = std::make_unsigned_t<Cap>;
	static Cap value(Wide amount) {
		assert(std::numeric_limits<Cap>::min() <= amount && amount <= std::numeric_limits<Cap>::max());
		return Cap(amount);
	}
	static Residual amount(Wide value) {
		assert(0 <= value && value <= Wide(std::numeric_limits<Residual>::max()));
		return Residual(value);
	}
	static Residual capacity(Cap lower, Cap upper) {
		assert(lower <= upper);
		return amount(Wide(upper) - Wide(lower));
	}
};

}


#line 7 "flow/min_cost_b_flow.hpp"

template<class Cap = std::int64_t, class Cost = std::int64_t, class Total = __int128_t>
class MinCostBFlow {
	static_assert(std::is_integral_v<Cap> && std::is_signed_v<Cap> && sizeof(Cap) <= 8);
	static_assert(std::is_integral_v<Cost> && std::is_signed_v<Cost> && sizeof(Cost) <= 8);
	static_assert(std::numeric_limits<Total>::is_integer && std::numeric_limits<Total>::is_signed);

  public:
	using capacity_type = Cap;
	using cost_type = Cost;
	using total_type = Total;
	struct Edge { int from, to; Cap cap, flow; Cost cost; Cap lower, upper; };
	struct Result {
		Total cost;
		std::vector<Cap> flow;
		std::vector<Cost> potential;
		Cap value;
	};

  private:
	using Bounds = flow_detail::CapacityBounds<Cap>;
	using Wide = typename Bounds::Wide;
	using Residual = typename Bounds::Residual;
	struct StoredEdge { int from, to; Cap lower, upper; Cost cost; };
	std::vector<Cap> supply_;
	std::vector<StoredEdge> edges_;
	std::optional<Result> state_;
	std::vector<Wide> delta_;
	bool active_ = false;
	void vertex([[maybe_unused]] int v) const { assert(0 <= v && v < size()); }
	void index([[maybe_unused]] int i) const { assert(0 <= i && i < edge_count()); }
	static Cap narrow(Wide value) {
		return Bounds::value(value);
	}
	static Residual capacity(Cap lower, Cap upper) {
		return Bounds::capacity(lower, upper);
	}
	std::optional<Result> solve_fallback(int s, int t, Cap lower, Cap upper, int objective,
		const std::vector<Wide>* values, const std::vector<Cap>* initial) const {
		int n = size(), m = edge_count();
		std::vector<Wide> balance(supply_.begin(), supply_.end());
		if (values) balance = *values;
		std::vector<Cost> costs;
		costs.reserve(2 * (std::size_t(m) + n + (s >= 0)));
		flow_detail::Graph<Residual> graph(n + 2);
		graph.reserve(std::size_t(m) + n + (s >= 0));
		auto insert = [&](int from, int to, Cap low, Cap high, Cost cost, Cap base) {
			Cap value = std::clamp(base, low, high);
			balance[from] -= Wide(value), balance[to] += Wide(value);
			int id = graph.add_edge(from, to, Bounds::amount(Wide(high) - Wide(value)));
			graph.arcs[2 * id + 1].cap = Bounds::amount(Wide(value) - Wide(low));
			costs.push_back(cost), costs.push_back(-cost);
		};
		for (int i = 0; i < m; ++i) {
			const auto& e = edges_[i];
			insert(e.from, e.to, e.lower, e.upper, objective ? Cost(0) : e.cost, initial ? (*initial)[i] : Cap(0));
		}
		if (s >= 0) insert(t, s, lower, upper, Cost(objective), Cap(0));
		Wide need = 0;
		for (int v = 0; v < n; ++v) {
			if (balance[v] > 0) {
				graph.add_edge(n, v, Bounds::amount(balance[v])), need += balance[v];
				costs.push_back(0), costs.push_back(0);
			} else if (balance[v] < 0) {
				graph.add_edge(v, n + 1, Bounds::amount(-balance[v]));
				costs.push_back(0), costs.push_back(0);
			}
		}
		Residual required = Bounds::amount(need);
		if (!required) {
			graph.add_edge(n, n + 1, Residual(1));
			costs.push_back(0), costs.push_back(0);
			required = 1;
		}
		graph.build();
		auto [sent, unused_cost] = flow_detail::scaling_flow<Residual, Cost, __uint128_t>(graph, costs, n, n + 1, required);
		(void) unused_cost;
		if (sent != required) return std::nullopt;
		Result result{Total(0), {}, {}, Cap(0)};
		result.flow.reserve(m);
		auto recovered = [&](int i, Cap low) {
			return narrow(Wide(low) + Wide(graph.arcs[2 * i + 1].cap));
		};
		for (int i = 0; i < m; ++i) {
			const auto& e = edges_[i];
			Cap value = recovered(i, e.lower);
			result.flow.push_back(value);
			if (!objective) result.cost += Total(value) * Total(e.cost);
		}
		if (s >= 0) result.value = recovered(m, lower);
		if (!objective) {
			std::vector<Wide> potential(n);
			bool changed = false;
			for (int round = 0; round < n; ++round) {
				changed = false;
				for (int i = 0; i < m; ++i) {
					const auto& e = edges_[i];
					if (graph.arcs[2 * i].cap && potential[e.to] > potential[e.from] + Wide(e.cost))
						potential[e.to] = potential[e.from] + Wide(e.cost), changed = true;
					if (graph.arcs[2 * i + 1].cap && potential[e.from] > potential[e.to] - Wide(e.cost))
						potential[e.from] = potential[e.to] - Wide(e.cost), changed = true;
				}
				if (!changed) break;
			}
			assert(!changed);
			result.potential.reserve(n);
			for (Wide value : potential) {
				assert(std::numeric_limits<Cost>::min() <= value && value <= std::numeric_limits<Cost>::max());
				result.potential.push_back(Cost(value));
			}
		}
		return result;
	}
	std::optional<Result> solve_impl(int s, int t, Cap lower, Cap upper, int objective,
		const std::vector<Wide>* values = nullptr, const std::vector<Cap>* initial = nullptr) const {
		int n = size(), m = edge_count();
		if (s >= 0) {
			Wide left = lower, right = upper;
			for (int v : {s, t}) {
				Wide low = -(values ? (*values)[v] : Wide(supply_[v])), high = low;
				for (const auto& e : edges_) {
					if (e.from == e.to) continue;
					if (e.from == v) low += e.lower, high += e.upper;
					if (e.to == v) low -= e.upper, high -= e.lower;
				}
				if (v == t) { Wide previous = low; low = -high, high = -previous; }
				left = std::max(left, low), right = std::min(right, high);
			}
			if (left > right) return std::nullopt;
			lower = narrow(left), upper = narrow(right);
			capacity(lower, upper);
		}
		std::vector<Wide> balance(supply_.begin(), supply_.end());
		if (values) balance = *values;
		Wide sum = 0;
		for (Wide b : balance) sum += b;
		if (sum) return std::nullopt;
		if (m && !objective && n <= std::numeric_limits<int>::max() / 2 - m - 1) {
			Result result{Total(0), {}, {}, s < 0 ? Cap(0) : lower};
			auto budget = std::max<std::uint64_t>(10000, std::min<std::uint64_t>(100000000, std::uint64_t(n) * m * 8));
			using Solver = flow_detail::NetworkSimplex<Residual, std::int64_t>;
			Solver solver(n, m + (lower < upper), budget);
			auto status = solver.try_circulation(edges_, balance, result, s, t, lower, upper);
			if (status == Solver::Status::infeasible) return std::nullopt;
			if (status == Solver::Status::optimal) {
				if (lower < upper) {
					result.value = result.flow.back();
					result.flow.pop_back();
				}
				return result;
			}
		}
		MinCostFlow<Residual, Cost, Total> graph(n + 2);
		graph.reserve(std::size_t(m) + n + (s >= 0));
		using BaseTotal = std::conditional_t<std::is_integral_v<Total> || std::is_same_v<Total, Wide>, __uint128_t, Total>;
		BaseTotal base_cost = 0;
		auto insert = [&](const StoredEdge& e, Cost cost) {
			bool reverse = cost < 0;
			Cap base = reverse ? e.upper : e.lower;
			balance[e.from] -= Wide(base), balance[e.to] += Wide(base);
			base_cost += BaseTotal(Wide(base) * Wide(cost));
			graph.add_edge(reverse ? e.to : e.from, reverse ? e.from : e.to,
				capacity(e.lower, e.upper), reverse ? -cost : cost);
		};
		for (const auto& e : edges_) insert(e, objective ? Cost(0) : e.cost);
		if (s >= 0) insert(StoredEdge{t, s, lower, upper, Cost(objective)}, Cost(objective));
		Wide need = 0;
		const Wide maximum = std::numeric_limits<Residual>::max();
		for (int v = 0; v < n; ++v) {
			if (balance[v] < -maximum || maximum < balance[v]) return solve_fallback(s, t, lower, upper, objective, values, initial);
			if (balance[v] > 0) {
				need += balance[v];
				if (need > maximum) return solve_fallback(s, t, lower, upper, objective, values, initial);
				graph.add_edge(n, v, Bounds::amount(balance[v]), 0);
			} else if (balance[v] < 0) graph.add_edge(v, n + 1, Bounds::amount(-balance[v]), 0);
		}
		auto [sent, cost] = need ? graph.flow(n, n + 1, Bounds::amount(need)) : std::pair<Residual, Total>{0, 0};
		if (Wide(sent) != need) return std::nullopt;
		Result result{Total(base_cost) + cost, {}, {}, Cap(0)};
		result.flow.reserve(m);
		for (int i = 0; i < m; ++i) {
			const auto& e = edges_[i];
			bool reverse = !objective && e.cost < 0;
			Cap base = reverse ? e.upper : e.lower;
			Wide delta = graph.get_edge(i).flow;
			result.flow.push_back(narrow(Wide(base) + (reverse ? -delta : delta)));
		}
		if (s >= 0) {
			Wide delta = graph.get_edge(m).flow;
			result.value = narrow(objective < 0 ? Wide(upper) - delta : Wide(lower) + delta);
		}
		if (!objective) {
			if (!need) result.potential.assign(n, Cost(0));
			else {
				const auto& p = graph.potentials();
				result.potential.assign(p.begin(), p.begin() + n);
			}
		}
		return result;
	}
	std::optional<Result> extreme_flow(int s, int t, Cap lower, Cap upper, int objective) const {
		vertex(s), vertex(t);
		assert(s != t);
		assert(lower <= upper);
		auto result = solve_impl(s, t, lower, upper, objective);
		if (!result) return std::nullopt;
		return solve(s, t, result->value);
	}

  public:
	explicit MinCostBFlow(int n = 0) {
		assert(0 <= n && n <= std::numeric_limits<int>::max() - 2);
		supply_.assign(n, Cap(0));
	}
	MinCostBFlow(const MinCostBFlow& other) : supply_(other.supply_), edges_(other.edges_), active_(other.active_) {
		if (active_) state_ = other.state_, delta_ = other.delta_;
	}
	MinCostBFlow& operator=(const MinCostBFlow& other) {
		if (this != &other) {
			supply_ = other.supply_, edges_ = other.edges_, active_ = other.active_;
			if (active_) state_ = other.state_, delta_ = other.delta_;
		}
		return *this;
	}
	MinCostBFlow(MinCostBFlow&&) = default;
	MinCostBFlow& operator=(MinCostBFlow&&) = default;
	int size() const { return int(supply_.size()); }
	int edge_count() const { return int(edges_.size()); }
	void reserve(std::size_t m) {
		assert(m <= std::size_t(std::numeric_limits<int>::max() / 2));
		edges_.reserve(m);
	}
	int add_edge(int from, int to, Cap lower, Cap upper, Cost cost) {
		vertex(from), vertex(to);
		capacity(lower, upper);
		assert(cost > std::numeric_limits<Cost>::min());
		assert(edges_.size() < std::size_t(std::numeric_limits<int>::max() / 2));
		int id = edge_count();
		edges_.push_back({from, to, lower, upper, cost});
		if (active_) {
			state_->flow.push_back(Cap(0));
			state_->potential.clear();
		}
		return id;
	}
	int add_edge(int from, int to, Cap upper, Cost cost) { return add_edge(from, to, Cap(0), upper, cost); }
	int add_edge_lower_bound(int from, int to, Cap lower, Cost cost) {
		return add_edge(from, to, lower, std::numeric_limits<Cap>::max(), cost);
	}
	Edge get_edge(int i) const {
		index(i);
		const auto& e = edges_[i];
		return {e.from, e.to, e.upper, active_ ? state_->flow[i] : Cap(0), e.cost, e.lower, e.upper};
	}
	std::vector<Edge> edges() const {
		std::vector<Edge> result;
		result.reserve(edges_.size());
		for (int i = 0; i < edge_count(); ++i) result.push_back(get_edge(i));
		return result;
	}
	void change_edge(int i, Cap lower, Cap upper, Cost cost) {
		index(i);
		capacity(lower, upper);
		assert(cost > std::numeric_limits<Cost>::min());
		edges_[i].lower = lower, edges_[i].upper = upper, edges_[i].cost = cost;
		reset_flow();
	}
	Cap supply(int v) const { vertex(v); return supply_[v]; }
	const std::vector<Cap>& supplies() const { return supply_; }
	void set_supply(int v, Cap amount) { vertex(v); supply_[v] = amount; reset_flow(); }
	void add_supply(int v, Cap amount) { vertex(v); supply_[v] = narrow(Wide(supply_[v]) + amount); reset_flow(); }
	void reset_supply() { std::fill(supply_.begin(), supply_.end(), Cap(0)); reset_flow(); }
	void reset_flow() { active_ = false; }
	const std::vector<Cost>& potentials() const {
		static const std::vector<Cost> empty;
		return active_ ? state_->potential : empty;
	}
	void clear() { edges_.clear(); reset_supply(); }
	std::optional<Result> solve() const { return solve_impl(-1, -1, 0, 0, 0); }
	std::optional<Result> solve(int s, int t, Cap amount) const { return solve(s, t, amount, amount); }
	std::optional<Result> solve(int s, int t, Cap lower, Cap upper) const {
		vertex(s), vertex(t);
		assert(s != t);
		assert(lower <= upper);
		return solve_impl(s, t, lower, upper, 0);
	}
	std::optional<std::pair<Cap, Total>> flow(int s, int t, Cap limit = std::numeric_limits<Cap>::max()) {
		vertex(s), vertex(t);
		assert(s != t && limit >= 0);
		if (active_ && state_->potential.size() == std::size_t(size()) && !limit) {
			state_->value = 0;
			return std::pair<Cap, Total>{Cap(0), Total(0)};
		}
		std::vector<Wide> values;
		if (active_) {
			values.assign(supply_.begin(), supply_.end());
			for (int v = 0; v < size(); ++v) values[v] += delta_[v];
		}
		const auto* balance = active_ ? &values : nullptr;
		const auto* initial = active_ ? &state_->flow : nullptr;
		auto maximum = solve_impl(s, t, Cap(0), limit, -1, balance, initial);
		if (!maximum) return std::nullopt;
		if (active_ && state_->potential.size() == std::size_t(size()) && !maximum->value) {
			state_->value = 0;
			return std::pair<Cap, Total>{Cap(0), Total(0)};
		}
		auto result = solve_impl(s, t, maximum->value, maximum->value, 0, balance, initial);
		assert(result);
		Cap sent = result->value;
		Total cost = result->cost - (active_ ? state_->cost : Total(0));
		if (!active_) delta_.assign(size(), Wide(0));
		delta_[s] += Wide(sent), delta_[t] -= Wide(sent);
		state_ = std::move(result);
		active_ = true;
		return std::pair<Cap, Total>{sent, cost};
	}
	std::optional<Result> min_flow(int s, int t, Cap lower = 0, Cap upper = std::numeric_limits<Cap>::max()) const {
		return extreme_flow(s, t, lower, upper, 1);
	}
	std::optional<Result> max_flow(int s, int t, Cap lower = 0, Cap upper = std::numeric_limits<Cap>::max()) const {
		return extreme_flow(s, t, lower, upper, -1);
	}
	std::optional<std::pair<Cap, Cap>> flow_range(int s, int t, Cap lower = 0, Cap upper = std::numeric_limits<Cap>::max()) const {
		vertex(s), vertex(t);
		assert(s != t);
		assert(lower <= upper);
		auto first = solve_impl(s, t, lower, upper, 1);
		if (!first) return std::nullopt;
		if (lower == upper) return std::pair<Cap, Cap>{first->value, first->value};
		auto last = solve_impl(s, t, lower, upper, -1);
		assert(last);
		return std::pair<Cap, Cap>{first->value, last->value};
	}
};


#line 1 "components/fast_io.hpp"



#line 5 "components/fast_io.hpp"
#include <array>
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


#line 4 "test/min_cost_b_flow.test.cpp"

int main() {
	FastInput input;
	FastOutput output;
	int n = 0, m = 0;
	input.read(n), input.read(m);
	MinCostBFlow<> graph(n);
	graph.reserve(m);
	for (int v = 0; v < n; ++v) {
		std::int64_t supply = 0;
		input.read(supply);
		graph.set_supply(v, supply);
	}
	for (int i = 0; i < m; ++i) {
		int u = 0, v = 0;
		std::int64_t lower = 0, upper = 0, cost = 0;
		input.read(u), input.read(v), input.read(lower), input.read(upper), input.read(cost);
		graph.add_edge(u, v, lower, upper, cost);
	}
	auto result = graph.solve();
	if (!result) { output.println("infeasible"); return 0; }
	output.println(result->cost);
	for (auto potential : result->potential) output.println(potential);
	for (auto flow : result->flow) output.println(flow);
}
