#ifndef LEVEL_ANCESTOR_HPP
#define LEVEL_ANCESTOR_HPP

#include <algorithm>
#include <bit>
#include <cstddef>
#include <cstdint>
#include <vector>

namespace tree_detail {
class LevelAncestor {
	static constexpr unsigned stride = 4;
	std::vector<int> ladder;
	std::vector<std::size_t> sample;

public:
	static constexpr int min_jump = 2 * stride;
	void build(const std::vector<int> &parent, const std::vector<int> &depth, const std::vector<int> &preorder) {
		ladder.clear();
		ladder.reserve(preorder.size());
		sample.assign(1, 0);
		sample.reserve(1 + 2 * preorder.size() / stride);
		std::vector<int> leaf(parent.size());
		for (int v : preorder) leaf[v] = v;
		for (auto it = preorder.rbegin(); it != preorder.rend(); ++it) {
			int v = *it, p = parent[v];
			if (p >= 0 && depth[leaf[p]] < depth[leaf[v]]) leaf[p] = leaf[v];
		}
		std::vector<std::size_t> offset(parent.size());
		for (int v : preorder) if (parent[v] < 0 || leaf[v] != leaf[parent[v]]) {
			int u = leaf[v], bottom = depth[u];
			if (bottom - depth[v] < int(stride)) continue;
			auto length = std::min<std::int64_t>(bottom + 1LL, 5LL * (bottom - depth[v] + 1));
			auto origin = ladder.size() + bottom - stride;
			for (unsigned i = 0; i < stride; ++i) u = parent[u];
			for (int i = stride; i < length; ++i, u = parent[u]) {
				if (depth[u] >= depth[v]) offset[u] = origin;
				ladder.push_back(u);
			}
		}
		auto &path = leaf;
		std::size_t time = 0, length = 0;
		auto visit = [&] {
			if (++time % stride) return;
			auto distance = time & -time;
			sample.push_back(distance < length ? offset[path[length - 1 - distance]] : 0);
		};
		for (int v : preorder) {
			while (length > unsigned(depth[v])) --length, visit();
			path[length++] = v;
			visit();
		}
		while (length) --length, visit();
	}
	int ancestor(int preorder_index, int depth, unsigned k) const {
		std::size_t time = 2 * static_cast<std::size_t>(preorder_index) + 1 - depth;
		std::size_t step = std::bit_floor(k / 2);
		auto near = (time & -step) | step;
		return ladder[sample[near / stride] - (depth - k)];
	}
};
}

#endif
