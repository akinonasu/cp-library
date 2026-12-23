#ifndef FUNCTIONAL_GRAPH_HPP
#define FUNCTIONAL_GRAPH_HPP

#include "../components/level_ancestor.hpp"
#include <algorithm>
#include <bit>
#include "../components/assert.hpp"
#include <cstddef>
#include <cstdint>
#include <limits>
#include <span>
#include <stdexcept>
#include <string_view>
#include <utility>
#include <vector>

class FunctionalGraph {
	tree_detail::LevelAncestor ancestors_;
	bool paths_only_ = true, long_paths_ = false;
	std::vector<unsigned> ascendant_;
	std::vector<int> boundary_, in_, order_, cycle_vertices_, cycle_offsets_;
	void check([[maybe_unused]] int v) const { assert(0 <= v && v < size()); }

  public:
	std::vector<int> to, parent, cycle_id, cycle_position, entry, depth, subtree_size;
	FunctionalGraph() = default;
	explicit FunctionalGraph(std::vector<int> next) { build(std::move(next)); }
	void build(std::vector<int> next) {
		assert(next.size() <= std::size_t(std::numeric_limits<int>::max()));
		const int n = static_cast<int>(next.size());
		for ([[maybe_unused]] int v : next) assert(0 <= v && v < n);
		to = std::move(next);
		parent.resize(n);
		cycle_id.assign(n, 0);
		cycle_position.assign(n, -1);
		entry.resize(n);
		depth.assign(n, 0);
		subtree_size.assign(n, 1);
		in_.resize(n);
		order_.resize(n);
		cycle_vertices_.clear();
		cycle_offsets_.clear();
		auto &indegree = cycle_id;
		auto &peeled = order_;
		int count = 0;
		for (int v : to) ++indegree[v];
		for (int v = 0; v < n; ++v) if (!indegree[v]) peeled[count++] = v;
		long_paths_ = count <= n / 16;
		for (int i = 0; i < count; ++i) {
			int v = peeled[i], p = to[v];
			parent[v] = p;
			subtree_size[p] += subtree_size[v];
			if (!--indegree[p]) peeled[count++] = p;
		}
		cycle_vertices_.reserve(std::size_t(n) - count);
		int position = 0;
		for (int v = 0; v < n; ++v) if (indegree[v] && cycle_position[v] == -1) {
			int id = cycle_count(), start = static_cast<int>(cycle_vertices_.size()), u = v;
			cycle_offsets_.push_back(start);
			do {
				cycle_id[u] = id;
				cycle_position[u] = static_cast<int>(cycle_vertices_.size()) - start;
				cycle_vertices_.push_back(u);
				entry[u] = u;
				parent[u] = -1;
				position += subtree_size[u];
				in_[u] = position;
				u = to[u];
			} while (u != v);
		}
		assert(position == n);
		int max_depth = 0;
		bool branched = false;
		for (int i = count; i-- > 0;) {
			int v = peeled[i], p = to[v];
			cycle_id[v] = cycle_id[p];
			entry[v] = entry[p];
			depth[v] = depth[p] + 1;
			max_depth = std::max(max_depth, depth[v]);
			branched |= depth[p] != 0 && subtree_size[p] != subtree_size[v] + 1;
			in_[v] = in_[p];
			in_[p] -= subtree_size[v];
		}
		for (int v = 0; v < n; ++v) order_[--in_[v]] = v;
		paths_only_ = !branched;
		if (paths_only_ || max_depth <= 6) {
			ancestors_ = {};
			ascendant_.clear();
			boundary_.clear();
			return;
		}
		if (max_depth > tree_detail::LevelAncestor::min_jump) ancestors_.build(parent, depth, order_);
		else ancestors_ = {};
		boundary_.resize(n);
		ascendant_.resize(n);
		for (int v : order_) {
			unsigned first = in_[v] + 1, last = in_[v] + subtree_size[v];
			unsigned label = first == last ? first : last & -std::bit_floor(first ^ last);
			unsigned bit = label & -label;
			unsigned above = parent[v] < 0 ? 0 : ascendant_[parent[v]];
			ascendant_[v] = above | bit;
			if (parent[v] >= 0 && !(above & bit)) boundary_[label - 1] = in_[parent[v]];
		}
	}
	int size() const { return static_cast<int>(to.size()); }
	bool empty() const { return to.empty(); }
	int cycle_count() const { return static_cast<int>(cycle_offsets_.size()); }
	std::span<const int> cycle(int id) const {
		assert(0 <= id && id < cycle_count());
		int start = cycle_offsets_[id];
		int end = id + 1 < cycle_count() ? cycle_offsets_[id + 1] : static_cast<int>(cycle_vertices_.size());
		return std::span<const int>(cycle_vertices_).subspan(start, end - start);
	}
	int cycle_length(int v) const {
		check(v);
		return static_cast<int>(cycle(cycle_id[v]).size());
	}
	bool on_cycle(int v) const {
		check(v);
		return depth[v] == 0;
	}
	bool same_component(int u, int v) const {
		check(u), check(v);
		return cycle_id[u] == cycle_id[v];
	}
	int reachable_count(int v) const {
		check(v);
		return depth[v] + cycle_length(v);
	}
	int jump(int v, std::uint64_t k) const {
		check(v);
		if (k < std::uint64_t(depth[v])) {
			if (paths_only_) return order_[in_[v] - k];
			if (long_paths_) {
				int u = order_[in_[v] - k];
				if (depth[u] == depth[v] - int(k)) return u;
			}
			if (k >= tree_detail::LevelAncestor::min_jump)
				return ancestors_.ancestor(in_[v], depth[v], static_cast<unsigned>(k));
			for (; k; --k) v = to[v];
			return v;
		}
		k -= depth[v];
		v = entry[v];
		auto vertices = cycle(cycle_id[v]);
		std::size_t position = cycle_position[v] + k % vertices.size();
		if (position >= vertices.size()) position -= vertices.size();
		return vertices[position];
	}
	int jump(int v, std::string_view decimal) const {
		check(v);
		if (decimal.empty()) throw std::invalid_argument("FunctionalGraph jump");
		auto read = [&](std::size_t digits) {
			std::uint64_t value = 0;
			for (char c : decimal.substr(0, digits)) {
				if (c < '0' || c > '9') throw std::invalid_argument("FunctionalGraph jump");
				value = value * 10 + unsigned(c - '0');
			}
			decimal.remove_prefix(digits);
			return value;
		};
		if (decimal.size() <= 19) return jump(v, read(decimal.size()));
		const std::uint64_t length = cycle_length(v), distance = depth[v];
		std::uint64_t value = read((decimal.size() - 1) % 9 + 1);
		bool reached = value >= distance;
		while (!decimal.empty()) {
			value = value * 1000000000 + read(9);
			reached |= value >= distance;
			if (reached) value %= length;
		}
		if (!reached) return jump(v, value);
		return jump(entry[v], value + length - distance % length);
	}
	int dist(int u, int v) const {
		if (!same_component(u, v)) return -1;
		if (depth[v]) return in_[v] <= in_[u] && in_[u] < in_[v] + subtree_size[v] ? depth[u] - depth[v] : -1;
		int offset = cycle_position[v] - cycle_position[entry[u]];
		if (offset < 0) offset += cycle_length(v);
		return depth[u] + offset;
	}
	int lca(int u, int v) const {
		check(u), check(v);
		if (entry[u] != entry[v]) return -1;
		unsigned a = in_[u] + 1, b = in_[v] + 1;
		if (paths_only_) {
			if (a > b) std::swap(u, v);
			return in_[v] < in_[u] + subtree_size[u] ? u : entry[u];
		}
		if (long_paths_ && a - depth[u] == b - depth[v]) return a < b ? u : v;
		if (a == b) return u;
		if (ascendant_.empty()) {
			while (depth[u] > depth[v]) u = to[u];
			while (depth[v] > depth[u]) v = to[v];
			while (u != v) u = to[u], v = to[v];
			return u;
		}
		unsigned x = ascendant_[u], y = ascendant_[v];
		unsigned common = x & y & -std::bit_floor(a ^ b);
		assert(common);
		unsigned below = (common & -common) - 1;
		auto enter = [&](unsigned pos, unsigned path) {
			unsigned side = path & below;
			if (!side) return int(pos - 1);
			unsigned bit = std::bit_floor(side);
			return boundary_[((pos & -bit) | bit) - 1];
		};
		return order_[std::min(enter(a, x), enter(b, y))];
	}
	std::pair<int, int> subtree(int v) const {
		check(v);
		return {in_[v], in_[v] + subtree_size[v]};
	}
	int vertex_at(int position) const {
		assert(0 <= position && position < size());
		return order_[position];
	}
	std::vector<std::vector<int>> forest() const {
		std::vector<std::vector<int>> result(size());
		for (int v = 0; v < size(); ++v) if (parent[v] != -1) {
			result[v].push_back(parent[v]);
			result[parent[v]].push_back(v);
		}
		return result;
	}
};

#endif
