#ifndef CYCLE_DETECTION_HPP
#define CYCLE_DETECTION_HPP

#include <algorithm>
#include "../components/assert.hpp"
#include <cstddef>
#include <limits>
#include <optional>
#include <span>
#include <utility>
#include <vector>

struct GraphCycle {
	std::vector<int> vertices, edges;
};

template<bool Directed>
[[nodiscard]] std::optional<GraphCycle> cycle_detection(int n, std::span<const std::pair<int, int>> edges) {
	assert(n >= 0 && edges.size() <= std::size_t(std::numeric_limits<int>::max()));
	if (edges.empty()) return std::nullopt;
	GraphCycle result;
	auto &[vertices, ids] = result;
	if constexpr (Directed) {
		struct Vertex { int head = -1, position = -1; };
		std::vector<Vertex> graph(n);
		std::vector<int> next(edges.size());
		for (int i = 0; i < int(edges.size()); ++i) {
			auto [u, v] = edges[i];
			assert(0 <= u && u < n && 0 <= v && v < n);
			if (u == v) return GraphCycle{{u}, {i}};
			next[i] = std::exchange(graph[u].head, i);
		}
		vertices.reserve(std::min<std::size_t>(n, edges.size()));
		for (int root = 0; root < n; ++root) {
			if (graph[root].head < 0) continue;
			graph[root].position = 0;
			vertices.push_back(root);
			while (!vertices.empty()) {
				int &id = graph[vertices.back()].head;
				if (id < 0) {
					vertices.pop_back();
					if (!vertices.empty()) {
						int &parent = graph[vertices.back()].head;
						parent = next[parent];
					}
					continue;
				}
				int v = edges[id].second;
				auto &target = graph[v];
				if (target.head < 0) id = next[id];
				else if (target.position >= 0) {
					vertices.erase(vertices.begin(), vertices.begin() + target.position);
					ids.reserve(vertices.size());
					for (int u : vertices) ids.push_back(graph[u].head);
					return result;
				} else {
					target.position = int(vertices.size());
					vertices.push_back(v);
				}
			}
		}
		return std::nullopt;
	} else {
		int m = std::min(n, int(edges.size()));
		struct Vertex { int degree = 0, incident = 0; };
		std::vector<Vertex> graph(n);
		for (int i = 0; i < m; ++i) {
			auto [u, v] = edges[i];
			assert(0 <= u && u < n && 0 <= v && v < n);
			if (u == v) return GraphCycle{{u}, {i}};
			++graph[u].degree, graph[u].incident ^= i;
			++graph[v].degree, graph[v].incident ^= i;
		}
		auto opposite = [&](int id, int v) { return edges[id].first ^ edges[id].second ^ v; };
		int remaining = m;
		for (int u = 0; u < n; ++u) {
			int v = u;
			while (graph[v].degree == 1) {
				int id = graph[v].incident;
				graph[v].degree = 0;
				v = opposite(id, v);
				--graph[v].degree, graph[v].incident ^= id;
				--remaining;
			}
		}
		if (!remaining) return std::nullopt;
		int first = 0;
		while (!graph[edges[first].first].degree || !graph[edges[first].second].degree) ++first;
		vertices.reserve(remaining);
		ids.reserve(remaining);
		int start = edges[first].first, u = start, id = first;
		do {
			vertices.push_back(u);
			ids.push_back(id);
			u = opposite(id, u);
			if (u == start) return result;
			id ^= graph[u].incident;
		} while (graph[u].degree == 2);
		vertices.clear(), ids.clear();
		std::vector<int> position(n, -1);
		for (int i = first; i < m; ++i) {
			auto [a, b] = edges[i];
			if (!graph[a].degree || !graph[b].degree) continue;
			for (int v : {a, b}) {
				if (graph[v].degree == 2) continue;
				if (position[v] == -1) position[v] = i;
				else graph[v].incident = i;
			}
		}
		u = start;
		int previous = -1;
		while (position[u] >= -1) {
			int edge = graph[u].degree == 2 ? (previous < 0 ? first : graph[u].incident ^ previous)
				: (previous == position[u] ? graph[u].incident : position[u]);
			position[u] = -2 - int(vertices.size());
			vertices.push_back(u);
			ids.push_back(edge);
			previous = edge;
			u = opposite(edge, u);
		}
		int prefix = -2 - position[u];
		vertices.erase(vertices.begin(), vertices.begin() + prefix);
		ids.erase(ids.begin(), ids.begin() + prefix);
		return result;
	}
}

#endif
