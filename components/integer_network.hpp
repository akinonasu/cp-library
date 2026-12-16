#ifndef CP_LIBRARY_INTEGER_NETWORK_HPP
#define CP_LIBRARY_INTEGER_NETWORK_HPP

#include "integer_programming_model.hpp"
#include "min_cost_circulation.hpp"
#include "min_cost_simplex.hpp"
#include "../graph/hungarian.hpp"
#include "../graph/maximum_independent_set.hpp"
#include <algorithm>
#include <cstdint>
#include <limits>
#include <optional>
#include <utility>
#include <vector>

namespace integer_programming_detail {

inline bool independent_set(const Model& model, std::optional<Result>& out) {
	int n = int(model.cost.size());
	if (!n || !model.cost[0]) return false;
	int sign = model.cost[0] > 0 ? 1 : -1;
	for (int i = 0; i < n; ++i)
		if (model.lower[i] != 0 || model.upper[i] != 1 || model.cost[i] != model.cost[0]) return false;
	std::vector<std::pair<int, int>> edges;
	for (const auto& row : model.rows) {
		if (row.rhs != sign || row.terms.size() != 2) return false;
		auto [u, a] = row.terms[0];
		auto [v, b] = row.terms[1];
		if (a != sign || b != sign) return false;
		edges.emplace_back(u, v);
	}
	auto chosen = maximum_independent_set(n, edges);
	int count = int(chosen.size());
	out = Result{model.cost[0] * (sign > 0 ? count : n - count), std::vector<Int>(n, sign < 0)};
	for (int i : chosen) out->x[i] = sign > 0;
	return true;
}

struct NetworkModel {
	struct Node {
		const Row* row;
		Wide lower, upper;
		int sign = 0;
	};
	struct Column {
		int ends[2] = {-1, -1}, coeff[2] = {};
	};
	std::vector<Node> nodes;
	std::vector<Column> columns;
	bool positive = true;

	int insert(const Model& model, const Row& row) {
		auto [first, sign] = row.terms.front();
		for (int id : columns[first].ends) if (id >= 0) {
			const auto& other = nodes[id].row->terms;
			Wide factor = sign * other.front().second;
			if (std::equal(row.terms.begin(), row.terms.end(), other.begin(), other.end(),
				[&](Term x, Term y) { return x.first == y.first && x.second == factor * y.second; })) return id;
		}
		int id = int(nodes.size());
		Wide lower = 0, upper = 0;
		for (auto [j, a] : row.terms) {
			auto& col = columns[j];
			if (col.ends[1] >= 0 || (a != 1 && a != -1)) return -1;
			int k = col.ends[0] >= 0;
			col.ends[k] = id;
			col.coeff[k] = int(a * sign);
			if (a == sign) lower += model.lower[j], upper += model.upper[j];
			else lower -= model.upper[j], upper -= model.lower[j], positive = false;
		}
		nodes.push_back({&row, lower, upper});
		return id;
	}

	bool orient() {
		int m = int(nodes.size());
		std::vector<int> queue;
		for (int i = 0; i < m; ++i) if (!nodes[i].sign) {
			nodes[i].sign = 1;
			queue.push_back(i);
			while (!queue.empty()) {
				int u = queue.back();
				queue.pop_back();
				for (auto [j, a] : nodes[u].row->terms) {
					const auto& col = columns[j];
					if (col.ends[1] < 0) continue;
					int v = col.ends[col.ends[0] == u];
					int sign = -nodes[u].sign * col.coeff[0] * col.coeff[1];
					if (!nodes[v].sign) nodes[v].sign = sign, queue.push_back(v);
					else if (nodes[v].sign != sign) return false;
				}
			}
		}
		for (auto& col : columns) {
			int& u = col.ends[0];
			int& v = col.ends[1];
			if (v < 0) v = m;
			if (u < 0) u = m;
			else if (nodes[u].sign != col.coeff[0]) std::swap(u, v);
		}
		return true;
	}

	bool assignment(const Model& model, std::optional<Result>& out) const {
		if (!positive || nodes.empty()) return false;
		int n = int(columns.size()), m = int(nodes.size());
		std::vector<int> index(m);
		int left = 0, right = 0, required = 0;
		for (int i = 0; i < m; ++i) {
			if (nodes[i].upper != 1 || nodes[i].lower < 0) return false;
			required += int(nodes[i].lower);
			index[i] = nodes[i].sign > 0 ? left++ : right++;
		}
		bool transpose = left > right;
		if (transpose) std::swap(left, right);
		std::size_t size = std::size_t(left) * right;
		if (!left || size > 2 * columns.size()) return false;
		std::vector<Wide> weights(size);
		std::vector<int> ids(size, -1);
		Wide bonus = (Wide(left) << 64) + 1;
		for (int j = 0; j < n; ++j) {
			int u = columns[j].ends[transpose], v = columns[j].ends[!transpose];
			if (u == m || v == m || model.lower[j] != 0 || model.upper[j] < 1) return false;
			std::size_t p = std::size_t(index[u]) * right + index[v];
			Wide weight = model.cost[j] + bonus * (nodes[u].lower + nodes[v].lower);
			if (weight > weights[p]) weights[p] = weight, ids[p] = j;
		}
		Hungarian<Wide> match(left, right, weights.data(), right, true);
		Result result{0, std::vector<Int>(n)};
		for (int i = 0; i < left; ++i) {
			int j = ids[std::size_t(i) * right + match.row_to_col[i]];
			if (j < 0) continue;
			auto [u, v] = columns[j].ends;
			required -= int(nodes[u].lower + nodes[v].lower);
			result.x[j] = 1;
			result.value += model.cost[j];
		}
		if (!required) out = std::move(result);
		return true;
	}

	bool flow(const Model& model, std::optional<Result>& out) const {
		int n = int(columns.size()), m = int(nodes.size());
		int s = m + 1, t = m + 2;
		flow_detail::Graph<Wide> graph(m + 3);
		graph.reserve(n + 2 * m + 1);
		std::vector<Wide> costs, balance(m + 1);
		costs.reserve(2 * (n + 2 * m + 1));
		auto add = [&](int u, int v, Wide cap, Wide cost) {
			graph.add_edge(u, v, cap);
			costs.push_back(cost), costs.push_back(-cost);
		};
		auto bounded = [&](int u, int v, Wide lower, Wide upper, Wide cost) {
			Wide base = cost > 0 ? upper : lower;
			balance[u] -= base, balance[v] += base;
			if (cost > 0) add(v, u, upper - lower, cost);
			else add(u, v, upper - lower, -cost);
		};
		for (int j = 0; j < n; ++j)
			bounded(columns[j].ends[0], columns[j].ends[1], model.lower[j], model.upper[j], model.cost[j]);
		for (int i = 0; i < m; ++i) {
			const auto& node = nodes[i];
			if (node.sign > 0) bounded(m, i, node.lower, node.upper, 0);
			else bounded(i, m, node.lower, node.upper, 0);
		}
		Wide need = 0;
		for (int i = 0; i <= m; ++i) {
			if (balance[i] > 0) add(s, i, balance[i], 0), need += balance[i];
			if (balance[i] < 0) add(i, t, -balance[i], 0);
		}
		if (need) {
			graph.build();
			auto solution = flow_detail::simplex_flow<Wide, Wide, __uint128_t>(graph, costs, s, t, need);
			if (!solution) {
				using Cap = std::uint64_t;
				if (need > std::numeric_limits<Cap>::max()) return false;
				flow_detail::Graph<Cap> fallback(graph.n);
				fallback.reserve(graph.arcs.size() / 2);
				for (const auto& e : graph.arcs) fallback.arcs.push_back({e.to, Cap(std::min(need, e.cap))});
				fallback.build();
				auto [sent, cost] = flow_detail::scaling_flow<Cap, Wide, __uint128_t>(fallback, costs, s, t, Cap(need));
				if (sent != need) return true;
				for (int j = 0; j < n; ++j) graph.arcs[2 * j + 1].cap = fallback.arcs[2 * j + 1].cap;
			} else if (solution->first != need) return true;
		}
		Result result{0, std::vector<Int>(n)};
		for (int j = 0; j < n; ++j) {
			Wide delta = graph.arcs[2 * j + 1].cap;
			result.x[j] = Int(model.cost[j] > 0 ? model.upper[j] - delta : model.lower[j] + delta);
			result.value += model.cost[j] * result.x[j];
		}
		out = std::move(result);
		return true;
	}
};

inline bool network(const Model& model, std::optional<Result>& out) {
	out.reset();
	if (model.cost.size() + 3 * model.rows.size() + 5 > std::size_t(std::numeric_limits<int>::max() / 4)) return false;
	for (std::size_t j = 0; j < model.cost.size(); ++j)
		if (model.lower[j] > model.upper[j]) return true;
	if (independent_set(model, out)) return true;
	NetworkModel graph;
	graph.columns.resize(model.cost.size());
	for (const auto& row : model.rows) {
		if (row.terms.empty()) {
			if (row.rhs < 0) return true;
			continue;
		}
		Wide sign = row.terms.front().second;
		if (sign != 1 && sign != -1) return false;
		int id = graph.insert(model, row);
		if (id < 0) return false;
		auto& node = graph.nodes[id];
		if (sign > 0) node.upper = std::min(node.upper, row.rhs);
		else if (row.rhs < -node.upper) return true;
		else node.lower = std::max(node.lower, -row.rhs);
		if (node.lower > node.upper) return true;
	}
	return graph.orient() && (graph.assignment(model, out) || graph.flow(model, out));
}

}

#endif
