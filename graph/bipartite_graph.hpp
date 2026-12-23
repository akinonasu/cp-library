#ifndef BIPARTITE_GRAPH_HPP
#define BIPARTITE_GRAPH_HPP

#include "bipartite_matching.hpp"
#include "../components/undirected_csr.hpp"
#include <span>
#include <algorithm>
#include "../components/assert.hpp"
#include <cstddef>
#include <limits>
#include <optional>
#include <utility>
#include <vector>

class BipartiteGraph {
	static constexpr int block = 32;
	bool bipartite_ = true;
	std::vector<int> right_prefix_;
	std::vector<int> color_, left_, right_;
	BipartiteMatching matching_{0, 0};
	std::vector<int> restore(BipartiteMatching::VertexSet vertices) const {
		std::vector<int> result;
		result.reserve(vertices.left.size() + vertices.right.size());
		for (int v : vertices.left) result.push_back(left_[v]);
		for (int v : vertices.right) result.push_back(right_[v]);
		return result;
	}

  public:
	BipartiteGraph() = default;
	explicit BipartiteGraph(const std::vector<std::vector<int>>& graph) { build(graph); }
	BipartiteGraph(int n, std::span<const std::pair<int, int>> edges) { build(n, edges); }
	bool build(int n, std::span<const std::pair<int, int>> edges) {
		return build_lists(n, UndirectedVertexCSR(n, edges));
	}
	bool build(const std::vector<std::vector<int>>& graph) {
		assert(graph.size() < std::size_t(std::numeric_limits<int>::max()));
		return build_lists(static_cast<int>(graph.size()), graph);
	}

  private:
	template <class Graph>
	bool build_lists(int n, const Graph& graph) {
		bipartite_ = true;
		color_.assign(n, -1);
		left_.clear(), right_.clear(), right_prefix_.clear();
		matching_ = BipartiteMatching(0, 0);
		std::vector<int> queue;
		queue.reserve(n);
		for (int root = 0; root < n; ++root) if (color_[root] < 0) {
			color_[root] = 0;
			if (graph[root].empty()) continue;
			queue.clear();
			queue.push_back(root);
			for (std::size_t head = 0; head < queue.size(); ++head) {
				int v = queue[head];
				for (int to : graph[v]) {
					assert(0 <= to && to < n);
					if (color_[to] < 0) color_[to] = color_[v] ^ 1, queue.push_back(to);
					else if (color_[to] == color_[v]) return bipartite_ = false;
				}
			}
		}
		auto& index = queue;
		index.resize(n);
		right_prefix_.reserve((std::size_t(n) + block - 1) / block);
		std::size_t m = 0;
		for (int v = 0; v < n; ++v) {
			if (v % block == 0) right_prefix_.push_back(static_cast<int>(right_.size()));
			auto& side = color_[v] ? right_ : left_;
			index[v] = static_cast<int>(side.size());
			side.push_back(v);
			if (!color_[v]) {
				assert(graph[v].size() <= std::size_t(std::numeric_limits<int>::max()) - m);
				m += graph[v].size();
			}
		}
		matching_ = BipartiteMatching(static_cast<int>(left_.size()), static_cast<int>(right_.size()));
		matching_.reserve(m);
		for (int v : left_) for (int to : graph[v]) matching_.add_edge(index[v], index[to]);
		return true;
	}

  public:
	int size() const { return static_cast<int>(color_.size()); }
	bool empty() const { return color_.empty(); }
	bool is_bipartite() const { return bipartite_; }
	const std::vector<int>& coloring() const { assert(bipartite_); return color_; }
	int matching_size() { assert(bipartite_); return matching_.build(); }
	std::vector<std::pair<int, int>> maximum_matching() {
		assert(bipartite_);
		auto result = matching_.edges();
		for (auto& [u, v] : result) u = left_[u], v = right_[v];
		return result;
	}
	std::vector<int> mates() {
		assert(bipartite_);
		std::vector<int> result(size(), -1);
		for (auto [u, v] : maximum_matching()) result[u] = v, result[v] = u;
		return result;
	}
	std::vector<int> minimum_vertex_cover() {
		assert(bipartite_);
		return restore(matching_.minimum_vertex_cover());
	}
	std::vector<int> maximum_independent_set() {
		assert(bipartite_);
		return restore(matching_.maximum_independent_set());
	}
	std::optional<std::vector<std::pair<int, int>>> minimum_edge_cover() {
		assert(bipartite_);
		auto ids = matching_.minimum_edge_cover();
		if (!ids) return std::nullopt;
		std::vector<std::pair<int, int>> result;
		result.reserve(ids->size());
		for (int id : *ids) {
			auto [u, v] = matching_.get_edge(id);
			result.emplace_back(left_[u], right_[v]);
		}
		return result;
	}
	std::optional<std::vector<std::pair<int, int>>> matching_covering(const std::vector<int>& required) const {
		assert(bipartite_);
		if (required.empty()) return std::vector<std::pair<int, int>>{};
		BipartiteMatching::VertexSet vertices;
		if (required.size() <= color_.size() / block) {
			for (int v : required) {
				assert(0 <= v && v < size());
				int r = right_prefix_[v / block] + int(std::count(color_.begin() + v / block * block, color_.begin() + v, 1));
				if (color_[v]) vertices.right.push_back(r);
				else vertices.left.push_back(v - r);
			}
		} else {
			std::vector<unsigned char> selected(size());
			for (int v : required) {
				assert(0 <= v && v < size());
				selected[v] = 1;
			}
			for (int u = 0; u < int(left_.size()); ++u) if (selected[left_[u]]) vertices.left.push_back(u);
			for (int v = 0; v < int(right_.size()); ++v) if (selected[right_[v]]) vertices.right.push_back(v);
		}
		auto result = matching_.matching_covering(vertices);
		if (result) for (auto& [u, v] : *result) u = left_[u], v = right_[v];
		return result;
	}
};

#endif
