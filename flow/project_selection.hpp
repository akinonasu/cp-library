#ifndef PROJECT_SELECTION_HPP
#define PROJECT_SELECTION_HPP

#include "max_flow.hpp"
#include <array>
#include <cassert>
#include <cstddef>
#include <cstdint>
#include <limits>
#include <optional>
#include <type_traits>
#include <utility>
#include <vector>

template<class Cost = std::int64_t> class ProjectSelection {
	static_assert(std::is_integral_v<Cost> && std::is_signed_v<Cost> && sizeof(Cost) <= 8);
	using Wide = __int128_t;
	using Cap = std::uint64_t;
	struct Edge { int from, to; Cap cost; };
	int n_;
	bool forced_ = false;
	Wide constant_ = 0;
	std::vector<__uint128_t> unary_;
	std::vector<bool> flipped_;
	std::vector<Edge> edges_, symmetric_;
	std::vector<std::pair<int, int>> hard_, equal_;
	void vertex([[maybe_unused]] int v) const { assert(0 <= v && v < n_); }
	bool orientation(int v) const { return !flipped_.empty() && flipped_[v]; }
	void unary(int v, Wide c0, Wide c1) {
		vertex(v);
		if (orientation(v)) std::swap(c0, c1);
		constant_ += c0;
		unary_[v] += c1 - c0;
	}
	static Cap capacity(Wide cost) {
		assert(0 <= cost && cost <= std::numeric_limits<Cap>::max());
		return static_cast<Cap>(cost);
	}
	void penalty(int from, int to, Wide cost) {
		assert(cost >= 0);
		if (cost && from != to) edges_.push_back({from, to, capacity(cost)});
	}
	void pair(int u, int v, std::array<Wide, 4> cost) {
		vertex(u), vertex(v);
		if (u == v) { unary(u, cost[0], cost[3]); return; }
		if (orientation(u)) std::swap(cost[0], cost[2]), std::swap(cost[1], cost[3]);
		if (orientation(v)) std::swap(cost[0], cost[1]), std::swap(cost[2], cost[3]);
		Wide delta = cost[1] + cost[2] - cost[0] - cost[3];
		assert(delta >= 0);
		constant_ += cost[0];
		unary_[u] += cost[3] - cost[1];
		unary_[v] += cost[1] - cost[0];
		penalty(u, v, delta);
	}
	void condition(int u, int v, bool u_value, bool v_value, Wide cost) {
		vertex(u), vertex(v);
		if (u == v) {
			if (u_value == v_value) unary(u, u_value ? 0 : cost, u_value ? cost : 0);
			return;
		}
		if (cost >= 0) {
			u_value = u_value != orientation(u), v_value = v_value != orientation(v);
			assert(!cost || u_value != v_value);
			penalty(u_value ? u : v, u_value ? v : u, cost);
			return;
		}
		std::array<Wide, 4> table{};
		table[2 * int(u_value) + int(v_value)] = cost;
		pair(u, v, table);
	}
	int auxiliary() {
		assert(unary_.size() < std::size_t(std::numeric_limits<int>::max() / 2 - 3));
		int v = static_cast<int>(unary_.size());
		unary_.push_back(0);
		return v;
	}

  public:
	using cost_type = Cost;
	using total_type = Wide;
	struct Result {
		Wide cost;
		std::vector<bool> selected;
	};
	explicit ProjectSelection(int n = 0) : n_(n) {
		assert(0 <= n && n <= std::numeric_limits<int>::max() / 2 - 3);
		unary_.resize(n);
	}
	ProjectSelection(int n, const std::vector<bool> &flipped) : ProjectSelection(n) {
		assert(flipped.size() == std::size_t(n));
		flipped_ = flipped;
	}
	int size() const { return n_; }
	bool is_flipped(int v) const { vertex(v); return orientation(v); }
	void add_constant(Wide cost) { constant_ += cost; }
	void add_cost(int v, Wide cost) { unary(v, 0, cost); }
	void add_cost(int v, Wide false_cost, Wide true_cost) { unary(v, false_cost, true_cost); }
	void add_cost_if(int v, bool value, Wide cost) { unary(v, value ? 0 : cost, value ? cost : 0); }
	void add_cost_if(int u, int v, bool u_value, bool v_value, Wide cost) {
		condition(u, v, u_value, v_value, cost);
	}
	void add_equal_cost(int u, int v, bool equal, Wide cost) {
		vertex(u), vertex(v);
		if (u == v) { if (equal) constant_ += cost; return; }
		bool internal_equal = equal != (orientation(u) != orientation(v));
		assert(!cost || (internal_equal ? cost < 0 : cost > 0));
		if (internal_equal) {
			assert(cost >= -Wide(std::numeric_limits<Cap>::max()));
			constant_ += cost;
			cost = -cost;
		}
		if (cost) symmetric_.push_back({u, v, capacity(cost)});
	}
	void add_pair_cost(int u, int v, Wide c00, Wide c01, Wide c10, Wide c11) {
		pair(u, v, {c00, c01, c10, c11});
	}
	void add_all_cost(const std::vector<int> &vertices, bool value, Wide cost) {
		for ([[maybe_unused]] int v : vertices) vertex(v);
		if (vertices.empty()) { constant_ += cost; return; }
		if (vertices.size() == 1) {
			add_cost_if(vertices[0], value, cost);
			return;
		}
		assert(-Wide(std::numeric_limits<Cap>::max()) <= cost && cost <= 0);
		if (!cost) return;
		for ([[maybe_unused]] int v : vertices) assert(orientation(v) == orientation(vertices[0]));
		value = value != orientation(vertices[0]);
		int aux = vertices.size() == 2 ? vertices[0] : auxiliary();
		if (value) unary_[aux] += cost;
		else constant_ += cost, unary_[aux] -= cost;
		for (int v : vertices) {
			if (value) penalty(aux, v, -cost);
			else penalty(v, aux, -cost);
		}
	}
	void add_any_cost(const std::vector<int> &vertices, bool value, Wide cost) {
		if (vertices.empty()) return;
		if (vertices.size() == 1) { add_cost_if(vertices[0], value, cost); return; }
		assert(cost >= 0);
		add_all_cost(vertices, !value, -cost);
		constant_ += cost;
	}
	void force(int v, bool value) {
		vertex(v);
		value = value != orientation(v);
		forced_ = true;
		hard_.emplace_back(value ? -1 : v, value ? v : -2);
	}
	void forbid(int u, int v, bool u_value, bool v_value) {
		vertex(u), vertex(v);
		if (u == v) {
			if (u_value == v_value) force(u, !u_value);
			return;
		}
		u_value = u_value != orientation(u), v_value = v_value != orientation(v);
		assert(u_value != v_value);
		hard_.emplace_back(u_value ? u : v, u_value ? v : u);
	}
	void force_equal(int u, int v, bool equal = true) {
		vertex(u), vertex(v);
		if (u == v) {
			if (!equal) force(u, true), force(u, false);
			return;
		}
		assert(equal != (orientation(u) != orientation(v)));
		equal_.emplace_back(u, v);
	}
	std::optional<Result> solve() const {
		Wide bound = 0, base = constant_;
		if (edges_.empty() && symmetric_.empty() && hard_.empty() && equal_.empty()) {
			std::vector<bool> selected(n_);
			for (int v = 0; v < n_; ++v) {
				const Wide x = Wide(unary_[v]);
				bound += x < 0 ? -x : x;
				base += x < 0 ? x : 0;
				selected[v] = (x < 0) != orientation(v);
			}
			assert(bound < std::numeric_limits<Cap>::max());
			return Result{base, std::move(selected)};
		}
		std::size_t count = 0;
		for (Wide cost : unary_) {
			bound += cost < 0 ? -cost : cost;
			count += cost != 0;
			base += cost < 0 ? cost : 0;
		}
		const bool use_preflow = !forced_ && unary_.size() == std::size_t(n_) && bound > Wide(count) &&
			(symmetric_.empty() || symmetric_.size() + edges_.size() > 2 * unary_.size());
		count += edges_.size() + symmetric_.size() + hard_.size();
		const bool uniform = constant_ == base || bound == constant_ - base;
		for (const auto &edge : edges_) bound += Wide(edge.cost);
		for (const auto &edge : symmetric_) bound += 2 * Wide(edge.cost);
		assert(bound < Wide(std::numeric_limits<Cap>::max()));
		if (!forced_ && uniform) return result(base, std::vector<bool>(n_, base < constant_));
		if (bound < Wide(std::numeric_limits<std::uint32_t>::max()))
			return solve_cut<std::uint32_t>(count, bound, base, use_preflow);
		return solve_cut<Cap>(count, bound, base, use_preflow);
	}

  private:
	template<class C> std::optional<Result> solve_cut(std::size_t count, Wide bound, Wide base, bool preflow) const {
		const C infinity = static_cast<C>(bound + 1);
		const int source = static_cast<int>(unary_.size()), sink = source + 1;
		MaxFlow<C> graph(source + 2);
		const bool compact = infinity <= std::numeric_limits<C>::max() / 2;
		graph.reserve(count + equal_.size() * (compact ? 1 : 2));
		auto symmetric = [&](int u, int v, C cost) {
			int id = graph.add_edge(u, v, 2 * cost);
			graph.change_edge(id, 2 * cost, cost);
		};
		for (auto [u, v] : hard_) graph.add_edge(u < 0 ? source : u, v < 0 ? sink : v, infinity);
		for (auto [u, v] : equal_) {
			if (compact) symmetric(u, v, infinity);
			else graph.add_edge(u, v, infinity), graph.add_edge(v, u, infinity);
		}
		using Balance = std::conditional_t<sizeof(C) == 4, std::int64_t, Wide>;
		struct Node {
			Balance cost;
			C in, out;
			int fixed;
		};
		std::vector<Node> nodes;
		if (preflow && hard_.empty() && equal_.empty()) {
			nodes.resize(source);
			for (auto [u, v, c] : edges_) nodes[u].out += C(c), nodes[v].in += C(c);
			for (auto [u, v, c] : symmetric_) {
				nodes[u].out += C(c), nodes[v].in += C(c);
				nodes[v].out += C(c), nodes[u].in += C(c);
			}
			for (int v = 0; v < source; ++v) {
				auto &node = nodes[v];
				const Balance cost = node.cost = Balance(unary_[v]);
				node.fixed = cost >= node.in ? 0 : -cost >= node.out ? 1 : -1;
			}
			base = constant_;
		}
		auto keep = [&](int u, int v, C forward, C reverse) {
			if (nodes.empty()) return true;
			const int x = nodes[u].fixed, y = nodes[v].fixed;
			if (x < 0 && y < 0) return true;
			const Balance amount = x == 0 || y == 1 ? -Balance(reverse) : Balance(forward);
			nodes[u].cost += amount;
			nodes[v].cost -= amount;
			return false;
		};
		for (auto [u, v, c] : symmetric_) if (keep(u, v, C(c), C(c))) symmetric(u, v, C(c));
		for (auto [u, v, c] : edges_) if (keep(u, v, C(c), 0)) graph.add_edge(u, v, C(c));
		for (int v = 0; v < source; ++v) {
			Balance cost = Balance(unary_[v]);
			if (!nodes.empty()) {
				cost = nodes[v].cost;
				base += cost < 0 ? cost : 0;
				if (nodes[v].fixed >= 0) continue;
			}
			if (cost < 0) graph.add_edge(source, v, C(-cost));
			else if (cost > 0) graph.add_edge(v, sink, C(cost));
		}
		if (preflow) {
			auto &residual = graph.graph_;
			residual.build();
			std::vector<int> labels;
			C cut = flow_detail::push_relabel_run<C, C, true>(residual, source, sink, &labels);
			std::vector<bool> chosen(n_);
			for (int v = 0; v < n_; ++v)
				chosen[v] = !nodes.empty() && nodes[v].fixed >= 0 ? nodes[v].fixed : labels[v] == graph.size();
			return result(base + Wide(cut), std::move(chosen));
		}
		C cut = graph.flow(source, sink, infinity);
		if (cut == infinity) return std::nullopt;
		return result(base + Wide(cut), graph.min_cut(source));
	}
	Result result(Wide cost, std::vector<bool> selected) const {
		selected.resize(n_);
		if (!flipped_.empty()) for (int v = 0; v < n_; ++v) selected[v] = selected[v] != flipped_[v];
		return Result{cost, std::move(selected)};
	}
};

#endif
