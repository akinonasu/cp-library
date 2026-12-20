#ifndef UNDIRECTED_CHINESE_POSTMAN_HPP
#define UNDIRECTED_CHINESE_POSTMAN_HPP

#include "../components/dijkstra_queue.hpp"
#include "../components/chinese_postman.hpp"
#include "../components/undirected_csr.hpp"
#include "general_weighted_matching.hpp"
#include <memory>

class UndirectedChinesePostman {
	using Graph = chinese_postman_detail::Graph;
	using Weight = chinese_postman_detail::Weight;
	Graph graph_;

	int connected_size(const UndirectedCSR &adj, int start) const {
		std::vector<unsigned char> seen(size());
		std::vector<int> work{start};
		seen[start] = 1;
		for (std::size_t head = 0; head < work.size(); ++head)
			for (auto arc : adj[work[head]]) if (!seen[arc.to]) {
				seen[arc.to] = 1;
				work.push_back(arc.to);
			}
		for (int v = 0; v < size(); ++v) if (!adj[v].empty() && !seen[v]) return 0;
		return int(work.size());
	}
	template<class Stop, class Update>
	void shortest_paths(const UndirectedCSR &adj, int start, std::vector<Weight> &distance, Stop stop, Update update) const {
		distance.assign(size(), std::numeric_limits<Weight>::max());
		distance[start] = 0;
		shortest_path_detail::DistanceQueue<Weight> queue;
		queue.push(0, start);
		while (!queue.empty()) {
			auto [d, u] = queue.pop();
			if (d != distance[u]) continue;
			if (stop(u)) return;
			for (auto [v, id] : adj[u]) if (u != v) {
				Weight next = d + graph_.edges[id].weight;
				if (next >= distance[v]) continue;
				distance[v] = next;
				update(v, id);
				queue.push(next, v);
			}
		}
	}

  public:
	using weight_type = Weight;
	using cost_type = chinese_postman_detail::Cost;
	using Result = chinese_postman_detail::Result;
	using Tour = chinese_postman_detail::Tour;

	explicit UndirectedChinesePostman(int n = 0) : graph_(n) {}
	int size() const { return graph_.n; }
	int edge_count() const { return int(graph_.edges.size()); }
	int add_edge(int u, int v, weight_type w) {
		assert(u == v || cost_type(size()) * w < std::numeric_limits<Weight>::max());
		return graph_.add_edge(u, v, w);
	}
	std::optional<Result> solve() const {
		if (!edge_count()) return Result{0, {}};
		UndirectedCSR adj(size(), graph_.endpoints());
		int active = connected_size(adj, graph_.edges.front().from);
		if (!active) return std::nullopt;
		auto result = graph_.base_result();
		std::vector<int> odd;
		for (int v = 0; v < size(); ++v) if (adj[v].size() % 2) odd.push_back(v);
		if (odd.empty()) return result;
		if (odd.size() > std::size_t(Graph::edge_limit)) throw std::length_error("Too many odd-degree vertices");
		if (edge_count() == active - 1) {
			result.cost *= 2;
			std::fill(result.multiplicity.begin(), result.multiplicity.end(), 2);
			return result;
		}
		std::vector<Weight> distance;
		const bool cache = odd.size() > 2 && odd.size() <= 4 + graph_.edges.size() / size();
		const std::size_t rows = cache ? odd.size() - 1 : 1;
		auto parents = std::make_unique_for_overwrite<int[]>(rows * size());
		auto duplicate_path = [&](int i, int j) {
			int u = odd[i], v = odd[j];
			auto parent = parents.get() + (cache ? std::size_t(i) * size() : 0);
			if (!cache)
				shortest_paths(adj, u, distance, [&](int x) { return x == v; }, [&](int x, int id) { parent[x] = id; });
			while (v != u) {
				int id = parent[v];
				++result.multiplicity[id];
				const auto &e = graph_.edges[id];
				result.cost += e.weight;
				v = e.from == v ? e.to : e.from;
			}
		};
		if (odd.size() == 2) {
			duplicate_path(0, 1);
			return result;
		}
		Weight maximum = 0;
		for (auto [u, v, w] : graph_.edges) if (u != v) maximum = std::max(maximum, w);
		const Weight shift = (size() - 1) * maximum + 1;
		GeneralWeightedMatching matching(int(odd.size()));
		std::vector<unsigned char> target(size());
		for (int v : odd) target[v] = 1;
		for (int i = 0; i + 1 < matching.size(); ++i) {
			target[odd[i]] = 0;
			int remaining = matching.size() - i - 1;
			auto stop = [&](int v) { return target[v] && --remaining == 0; };
			if (cache) {
				int *parent = parents.get() + std::size_t(i) * size();
				shortest_paths(adj, odd[i], distance, stop, [&](int v, int id) { parent[v] = id; });
			} else shortest_paths(adj, odd[i], distance, stop, [](int, int) {});
			for (int j = i + 1; j < matching.size(); ++j) matching.add_edge(i, j, shift - distance[odd[j]]);
		}
		matching.build();
		for (auto [i, j] : matching.edges()) duplicate_path(i, j);
		return result;
	}
	std::optional<Tour> solve_tour(int start = -1) const {
		assert(start == -1 || (0 <= start && start < size()));
		auto result = solve();
		if (!result) return std::nullopt;
		return graph_.tour<false>(std::move(*result), start);
	}
};

#endif
