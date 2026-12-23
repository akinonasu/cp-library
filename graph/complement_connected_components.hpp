#ifndef COMPLEMENT_CONNECTED_COMPONENTS_HPP
#define COMPLEMENT_CONNECTED_COMPONENTS_HPP

#include <algorithm>
#include <bit>
#include "../components/assert.hpp"
#include <cstdint>
#include <limits>
#include <numeric>
#include <span>
#include <utility>
#include <vector>

class ComplementConnectedComponents {
	bool built_ = false;
	std::vector<int> vertices_, boundaries_;
	void check_([[maybe_unused]] int v) const { assert(built_ && 0 <= v && v < n); }

  public:
	int n;
	std::vector<std::pair<int, int>> edges;
	std::vector<int> component;

	explicit ComplementConnectedComponents(int n = 0) : n(n) {
		assert(0 <= n && n < std::numeric_limits<int>::max());
	}
	int add_edge(int u, int v) {
		assert(0 <= u && u < n && 0 <= v && v < n);
		assert(edges.size() < std::size_t(std::numeric_limits<int>::max() / 2));
		built_ = false;
		edges.emplace_back(u, v);
		return int(edges.size()) - 1;
	}
	void build() {
		using Word = std::uint64_t;
		built_ = false;
		boundaries_.assign(1, 0);
		vertices_.resize(n);
		component.assign(n, 0);
		const int threshold = (n + 1) / 2;
		int rows = 0;
		if (n && edges.size() >= std::size_t(n - 1)) {
			for (auto [u, v] : edges) {
				rows += ++component[u] == threshold;
				rows += ++component[v] == threshold;
			}
		}
		if (!rows) {
			std::iota(vertices_.begin(), vertices_.end(), 0);
			std::fill(component.begin(), component.end(), 0);
			if (n) boundaries_.push_back(n);
			built_ = true;
			return;
		}

		const std::size_t width = (std::size_t(n) + 63) / 64;
		std::vector<Word> adjacent(rows * width), low(width), unseen(width);
		int tail = 0, row = 0;
		for (int v = 0; v < n; ++v) {
			Word bit = Word(1) << (v % 64);
			if (component[v] < threshold) {
				low[v / 64] |= bit;
				component[v] = -1;
				vertices_[tail++] = v;
			} else {
				unseen[v / 64] |= bit;
				component[v] = row++;
			}
		}
		auto mark = [&](int u, int v) {
			if (component[u] >= 0) adjacent[component[u] * width + v / 64] |= Word(1) << (v % 64);
		};
		for (auto [u, v] : edges) mark(u, v), mark(v, u);

		int head = tail;
		if (tail) {
			for (int v = 0; v < n; ++v) if (component[v] >= 0) {
				const Word *neighbors = adjacent.data() + component[v] * width;
				for (std::size_t j = 0; j < width; ++j) if (low[j] & ~neighbors[j]) {
					unseen[v / 64] ^= Word(1) << (v % 64);
					vertices_[tail++] = v;
					break;
				}
			}
		}
		std::size_t first = 0;
		while (boundaries_.back() < n) {
			if (tail == boundaries_.back()) {
				while (!unseen[first]) ++first;
				vertices_[tail++] = int(64 * first + std::countr_zero(unseen[first]));
				unseen[first] &= unseen[first] - 1;
			}
			while (head < tail && tail < n) {
				int v = vertices_[head++];
				const Word *neighbors = adjacent.data() + component[v] * width;
				for (std::size_t j = first; j < width; ++j) {
					Word next = unseen[j] & ~neighbors[j];
					unseen[j] &= neighbors[j];
					for (; next; next &= next - 1) vertices_[tail++] = int(64 * j + std::countr_zero(next));
				}
			}
			int id = int(boundaries_.size()) - 1;
			for (int i = boundaries_.back(); i < tail; ++i) component[vertices_[i]] = id;
			boundaries_.push_back(tail);
		}
		built_ = true;
	}
	int component_count() const { assert(built_); return int(boundaries_.size()) - 1; }
	bool same(int u, int v) const { check_(u), check_(v); return component[u] == component[v]; }
	std::span<const int> group(int id) const {
		assert(built_ && 0 <= id && id < component_count());
		return {vertices_.data() + boundaries_[id], std::size_t(boundaries_[id + 1] - boundaries_[id])};
	}
	std::vector<std::vector<int>> groups() const {
		std::vector<std::vector<int>> result(component_count());
		for (int i = 0; i < component_count(); ++i) {
			auto members = group(i);
			result[i].assign(members.begin(), members.end());
		}
		return result;
	}
};

#endif
