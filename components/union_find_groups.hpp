#ifndef UNION_FIND_GROUPS_HPP
#define UNION_FIND_GROUPS_HPP

#include <vector>

namespace union_find_detail {
inline std::vector<std::vector<int>> groups(const std::vector<int> &parent, int components, bool root_order) {
	int n = static_cast<int>(parent.size());
	std::vector<int> index(n, -1);
	std::vector<std::vector<int>> result;
	result.reserve(components);
	auto add = [&](int root) {
		index[root] = static_cast<int>(result.size());
		result.emplace_back().reserve(-parent[root]);
	};
	if (root_order)
		for (int v = 0; v < n; ++v) if (parent[v] < 0) add(v);
	auto locate = [&](auto &self, int v) -> int {
		if (index[v] < 0) {
			if (parent[v] < 0) add(v);
			else index[v] = self(self, parent[v]);
		}
		return index[v];
	};
	for (int v = 0; v < n; ++v) result[locate(locate, v)].push_back(v);
	return result;
}
}

#endif
