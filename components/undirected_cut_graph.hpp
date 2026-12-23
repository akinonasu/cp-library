#ifndef CP_UNDIRECTED_CUT_GRAPH_HPP
#define CP_UNDIRECTED_CUT_GRAPH_HPP

#include "../graph/block_cut_tree.hpp"
#include <algorithm>
#include "assert.hpp"
#include <cstddef>
#include <cstdint>
#include <limits>
#include <span>
#include <stdexcept>
#include <type_traits>
#include <utility>
#include <vector>

namespace undirected_cut_detail {
template<class Cap>
class Graph {
	static_assert(std::is_integral_v<Cap> && !std::is_same_v<Cap, bool> && sizeof(Cap) <= 8);
	int n_;

  public:
	struct Edge { int from, to; Cap cap; };

  private:
	std::vector<Edge> edges_;

  protected:
	struct Block {
		std::span<const int> vertices;
		std::span<const Edge> edges;
		__uint128_t total;
		bool connected;
		int size() const { return int(vertices.size()); }
		bool cycle() const { return size() >= 3 && vertices.size() == edges.size(); }
		template<class Visit>
		void cycle_path(Visit visit) const {
			std::vector<int> incident(size());
			int least = 0;
			for (int i = 0; i < size(); ++i) {
				auto [u, v, c] = edges[i];
				incident[u] ^= i, incident[v] ^= i;
				if (c < edges[least].cap) least = i;
			}
			int u = edges[least].from, prev = least;
			while (u != edges[least].to) {
				int id = incident[u] ^ prev;
				auto [from, to, c] = edges[id];
				int v = from ^ to ^ u;
				visit(u, v, __uint128_t(c) + edges[least].cap);
				prev = id, u = v;
			}
		}
	};

	static Cap narrow(__uint128_t value) {
		if (value > __uint128_t(std::numeric_limits<Cap>::max())) throw std::overflow_error("cut capacity");
		return Cap(value);
	}

	template<class Visit>
	void blocks(Visit visit) const {
		BlockCutTree graph(n_);
		for (const auto &e : edges_) if (e.cap && e.from != e.to) graph.add_edge(e.from, e.to);
		graph.build();
		const int count = graph.block_count();
		std::vector<int> order, owner(n_, -1), roots(count, -1);
		std::vector<char> seen(graph.node_count());
		int components = 0;
		for (int b = 0; b < count; ++b) if (!seen[b]) {
			++components;
			std::size_t first = order.size();
			order.push_back(b);
			seen[b] = true;
			for (std::size_t i = first; i < order.size(); ++i) {
				int c = order[i];
				for (int v : graph.group(c)) {
					if (owner[v] == -1) owner[v] = int(i);
					else roots[i] = v;
				}
				for (int a : graph.tree[c]) if (!seen[a]) {
					seen[a] = true;
					for (int d : graph.tree[a]) if (!seen[d]) order.push_back(d), seen[d] = true;
				}
			}
		}
		std::vector<int> head(count, -1), next(edge_count());
		for (int id = 0; id < edge_count(); ++id) {
			auto [u, v, c] = edges_[id];
			if (!c || u == v) continue;
			int part = std::max(owner[u], owner[v]);
			next[id] = head[part], head[part] = id;
		}
		std::vector<int> vertices;
		std::vector<Edge> local;
		for (int i = 0; i < count; ++i) {
			auto group = graph.group(order[i]);
			vertices.assign(group.begin(), group.end());
			if (roots[i] != -1) std::iter_swap(vertices.begin(), std::find(vertices.begin(), vertices.end(), roots[i]));
			for (int v = 0; v < int(vertices.size()); ++v) owner[vertices[v]] = v;
			local.clear();
			__uint128_t total = 0;
			for (int id = head[i]; id != -1; id = next[id]) {
				auto [u, v, c] = edges_[id];
				local.push_back({owner[u], owner[v], c});
				total += c;
			}
			visit(Block{vertices, local, total, components == 1}, roots[i] == -1);
		}
	}

  public:
	explicit Graph(int n = 0) : n_(n) { assert(0 <= n && n <= std::numeric_limits<int>::max() / 2 - 1); }
	int size() const { return n_; }
	int edge_count() const { return int(edges_.size()); }
	void reserve(std::size_t m) {
		assert(m <= std::size_t(std::numeric_limits<int>::max() / 2));
		edges_.reserve(m);
	}
	int add_edge(int u, int v, Cap cap = 1) {
		assert(0 <= u && u < n_ && 0 <= v && v < n_ && cap >= 0);
		assert(edge_count() < std::numeric_limits<int>::max() / 2);
		edges_.push_back({u, v, cap});
		return edge_count() - 1;
	}
	Edge get_edge(int id) const {
		assert(0 <= id && id < edge_count());
		return edges_[id];
	}
	const std::vector<Edge> &edges() const { return edges_; }
	void clear() { edges_.clear(); }
};
}

#endif
