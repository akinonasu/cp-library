#ifndef GENERAL_WEIGHTED_MATCHING_HPP
#define GENERAL_WEIGHTED_MATCHING_HPP

#include "general_matching.hpp"
#include "../components/sparse_weighted_blossom.hpp"
#include "../components/weighted_blossom.hpp"
#include "../components/weighted_matching_assignment.hpp"
#include <algorithm>
#include "../components/assert.hpp"
#include <cstddef>
#include <cstdint>
#include <deque>
#include <limits>
#include <memory>
#include <utility>
#include <vector>

class GeneralWeightedMatching {
public:
	using weight_type = std::int64_t;
	using total_type = __int128_t;
private:
	struct Edge { int u, v; weight_type w; };
	struct Record {
		Edge edge;
		std::size_t child[2]{};
	};
	struct Index {
		std::vector<std::size_t> root;
		std::deque<Record> records;
		explicit Index(int n) : root(n) {}
	};
	static constexpr int matrix_limit = weighted_matching_detail::assignment_size;
	int n;
	std::vector<int> weights;
	std::unique_ptr<Index> index;
	std::size_t count = 0, at_maximum = 0;
	weight_type maximum = 0;
	total_type total = 0;
	int cardinality = 0;
	bool built = true;
	static int checked_size(int n) { assert(0 <= n && n <= (std::numeric_limits<int>::max() - 1) / 2); return n; }
	void vertex([[maybe_unused]] int v) const { assert(0 <= v && v < n); }

	void add_sparse(int u, int v, weight_type w) {
		if (u > v) std::swap(u, v);
		auto *slot = &index->root[u];
		auto &records = index->records;
		for (unsigned key = unsigned(v); *slot; key >>= 1) {
			Record &record = records[*slot - 1];
			if (record.edge.v == v) {
				if (w > record.edge.w) record.edge.w = w, built = false;
				return;
			}
			slot = &record.child[key & 1];
		}
		if (count == records.size()) records.emplace_back();
		records[count] = Record{Edge{u, v, w}};
		*slot = ++count;
		built = false;
	}

	static void dense(int n, const std::vector<weight_type> &weights, weight_type maximum, std::vector<int> &mate) {
		std::int64_t bound = 4 * (std::int64_t(n) + 1);
		if (maximum <= std::numeric_limits<int>::max() / bound)
			weighted_matching_detail::Blossom<int>(n, weights, int(maximum)).solve(mate);
		else if (maximum <= std::numeric_limits<std::int64_t>::max() / bound)
			weighted_matching_detail::Blossom<std::int64_t>(n, weights, maximum).solve(mate);
		else weighted_matching_detail::Blossom<__int128_t>(n, weights, maximum).solve(mate);
	}

	static void pseudoforest(int n, const std::vector<Edge> &edges, std::vector<int> &mate) {
		std::vector<weight_type> gain(n);
		int omit = -1;
		if (int(edges.size()) == n) {
			for (int i = 0; i < n; ++i) if (gain[edges[i].v]++) { omit = i; break; }
			std::fill(gain.begin(), gain.end(), 0);
		}
		auto run = [&](std::vector<int> &partner, int x, int y) {
			total_type sum = 0;
			for (int i = int(edges.size()); i-- > 0;) {
				auto [u, v, w] = edges[i];
				if (i == omit || u == x || v == x || u == y || v == y) continue;
				if (gain[u] < w - gain[v]) gain[u] = w - gain[v], partner[u] = v;
			}
			for (int u = 0; u < n; ++u) {
				sum += gain[u];
				if (partner[u] > u) partner[partner[u]] = u;
			}
			return sum;
		};
		const total_type without = run(mate, -1, -1);
		if (omit == -1) return;
		auto [u, v, w] = edges[omit];
		std::fill(gain.begin(), gain.end(), 0);
		std::vector<int> other(n, -1);
		if (w + run(other, u, v) > without) {
			other[u] = v; other[v] = u;
			mate.swap(other);
		}
	}

	static constexpr int sparse_limit = 96;

	static bool use_assignment(int n, std::size_t m, weight_type maximum) {
		return n >= sparse_limit && n <= matrix_limit && maximum <= weighted_matching_detail::assignment_weight &&
			m * 32 >= std::size_t(n) * n;
	}

	static void assign(int n, std::size_t m, const std::vector<int> &weights, std::vector<int> &mate) {
		auto price = weighted_matching_detail::assignment(n, weights.data(), mate, m * 8 >= std::size_t(n) * n * 3);
		for (int i = 0; i < n; ++i) if (mate[i] < 0 && price[i] > 0) {
			weighted_matching_detail::SparseBlossom<int>(n, mate, std::move(price), weights.data());
			break;
		}
	}


	static void solve(int n, std::vector<Edge> &edges, std::vector<int> &mate) {
		if (edges.size() <= std::size_t(n)) return pseudoforest(n, edges, mate);
		weight_type lo = edges.front().w, hi = lo;
		for (const auto &e : edges) lo = std::min(lo, e.w), hi = std::max(hi, e.w);
		if (lo == hi && edges.size() <= std::size_t(std::numeric_limits<int>::max() / 2)) {
			GeneralMatching graph(n);
			graph.reserve(edges.size());
			for (const auto &e : edges) graph.add_edge(e.u, e.v);
			graph.build();
			mate.swap(graph.mate);
			return;
		}
		if (use_assignment(n, edges.size(), hi)) {
			std::vector<int> matrix(n * n);
			for (auto [u, v, w] : edges) matrix[u * n + v] = matrix[v * n + u] = int(w);
			return assign(n, edges.size(), matrix, mate);
		}
		if (n >= sparse_limit) return weighted_matching_detail::sparse_solve(n, edges, mate);
		std::vector<weight_type> matrix(std::size_t(n) * n);
		for (auto [u, v, w] : edges) matrix[std::size_t(u) * n + v] = matrix[std::size_t(v) * n + u] = w;
		dense(n, matrix, hi, mate);
	}

	weight_type matrix_weight(int u, int v) const {
		if (u > v) std::swap(u, v);
		const int hi = weights[u * n + v], lo = weights[v * n + u];
		if (hi >= 0) return hi;
		return (weight_type(hi & std::numeric_limits<int>::max()) << 32) | unsigned(lo);
	}

	void components() {
		std::vector<std::size_t> start;
		std::vector<std::pair<int, weight_type>> adj;
		if (index) {
			start.resize(n + 1);
			adj.resize(count * 2);
			for (std::size_t i = 0; i < count; ++i) {
				const auto &edge = index->records[i].edge;
				++start[edge.u]; ++start[edge.v];
			}
			for (int i = 1; i <= n; ++i) start[i] += start[i - 1];
			for (std::size_t i = 0; i < count; ++i) {
				auto [u, v, w] = index->records[i].edge;
				adj[--start[u]] = {v, w};
				adj[--start[v]] = {u, w};
			}
		}
		auto each = [&](int u, const auto &visit) {
			if (index) {
				for (std::size_t j = start[u]; j < start[u + 1]; ++j) visit(adj[j].first, adj[j].second);
			} else if (maximum <= std::numeric_limits<int>::max()) {
				const int *row = weights.data() + n * u;
				for (int v = 0; v < n; ++v) if (row[v]) visit(v, row[v]);
			} else {
				for (int v = 0; v < n; ++v) if (auto w = matrix_weight(u, v)) visit(v, w);
			}
		};
		std::fill(mate.begin(), mate.end(), -1);
		std::vector<int> id(n, -1), vertices, local;
		std::vector<Edge> edges;
		for (int root = 0; root < n; ++root) if (id[root] == -1) {
			vertices.clear();
			id[root] = 0;
			vertices.push_back(root);
			for (std::size_t i = 0; i < vertices.size() && vertices.size() < std::size_t(n); ++i)
				each(vertices[i], [&](int v, weight_type) {
					if (id[v] == -1) {
						id[v] = int(vertices.size());
						vertices.push_back(v);
					}
				});
			const int k = int(vertices.size());
			if (k <= 1) continue;
			if (k == n && !index && at_maximum != count && count > std::size_t(n) &&
				(n < sparse_limit || use_assignment(n, count, maximum))) {
				if (n >= sparse_limit) assign(n, count, weights, mate);
				else {
					std::vector<weight_type> wide(n * n);
					for (int u = 0; u < n; ++u)
						for (int v = 0; v < n; ++v) wide[u * n + v] = matrix_weight(u, v);
					dense(n, wide, maximum, mate);
				}
				for (int u = 0; u < n; ++u) if (u < mate[u]) {
					total += matrix_weight(u, mate[u]);
					++cardinality;
				}
				return;
			}
			edges.clear();
			if (k == n) edges.reserve(count);
			for (int i = 0; i < k; ++i) each(vertices[i], [&](int v, weight_type w) {
				if (i < id[v]) edges.push_back({i, id[v], w});
			});
			if (k == n) decltype(adj){}.swap(adj);
			local.assign(k, -1);
			solve(k, edges, local);
			for (int i = 0; i < k; ++i) if (local[i] >= 0) mate[vertices[i]] = vertices[local[i]];
			for (auto [u, v, w] : edges) if (local[u] == v) total += w, ++cardinality;
		}
	}
public:
	std::vector<int> mate;
	explicit GeneralWeightedMatching(int n = 0)
		: n(checked_size(n)), weights(n <= matrix_limit ? std::size_t(n) * n : 0),
		  index(n > matrix_limit ? std::make_unique<Index>(n) : nullptr), mate(n, -1) {}
	GeneralWeightedMatching(const GeneralWeightedMatching &other)
		: n(other.n), weights(other.weights), index(other.index ? std::make_unique<Index>(*other.index) : nullptr),
		  count(other.count), at_maximum(other.at_maximum), maximum(other.maximum), total(other.total),
		  cardinality(other.cardinality), built(other.built), mate(other.mate) {}
	GeneralWeightedMatching &operator=(const GeneralWeightedMatching &other) {
		if (this != &other) GeneralWeightedMatching(other).swap(*this);
		return *this;
	}
	GeneralWeightedMatching(GeneralWeightedMatching &&other) noexcept : GeneralWeightedMatching() { swap(other); }
	GeneralWeightedMatching &operator=(GeneralWeightedMatching &&other) noexcept {
		if (this != &other) { GeneralWeightedMatching moved(std::move(other)); swap(moved); }
		return *this;
	}
	int size() const { return n; }
	void add_edge(int u, int v, weight_type weight) {
		vertex(u); vertex(v);
		if (u == v || weight <= 0) return;
		if (n > matrix_limit) return add_sparse(u, v, weight);
		if (u > v) std::swap(u, v);
		auto &hi = weights[u * n + v], &lo = weights[v * n + u];
		const auto current = hi >= 0 ? weight_type(hi) : matrix_weight(u, v);
		if (weight <= current) return;
		count += current == 0;
		if (weight > maximum) maximum = weight, at_maximum = 1;
		else at_maximum += weight == maximum;
		if (weight <= std::numeric_limits<int>::max()) hi = lo = int(weight);
		else {
			hi = int(weight >> 32) | std::numeric_limits<int>::min();
			lo = int(weight);
		}
		built = false;
	}
	total_type build() {
		if (built) return total;
		total = 0; cardinality = 0;
		components();
		built = true; return total;
	}
	total_type weight() const { assert(built); return total; }
	int matching_size() const { assert(built); return cardinality; }
	std::vector<std::pair<int, int>> edges() const {
		assert(built);
		std::vector<std::pair<int, int>> result; result.reserve(cardinality);
		for (int u = 0; u < n; ++u) if (u < mate[u]) result.emplace_back(u, mate[u]);
		return result;
	}
	void clear() {
		std::fill(weights.begin(), weights.end(), 0);
		if (index) std::fill(index->root.begin(), index->root.end(), 0);
		std::fill(mate.begin(), mate.end(), -1);
		count = at_maximum = 0;
		maximum = 0; total = 0; cardinality = 0; built = true;
	}
	void swap(GeneralWeightedMatching &other) noexcept {
		using std::swap;
		swap(n, other.n); weights.swap(other.weights); swap(maximum, other.maximum);
		index.swap(other.index); swap(count, other.count); swap(at_maximum, other.at_maximum);
		swap(total, other.total); swap(cardinality, other.cardinality); swap(built, other.built); mate.swap(other.mate);
	}
};

#endif
