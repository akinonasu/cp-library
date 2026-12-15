#include "../../data_structure/persistent_union_find.hpp"
#include <algorithm>
#include <cassert>
#include <climits>
#include <numeric>
#include <random>
#include <vector>

int main() {
	OfflinePersistentUnionFind empty;
	assert(empty.solve().empty());
	empty.query_component_count(empty.initial_root());
	assert(empty.solve() == std::vector<int>{0});

	std::mt19937 rng(2026);
	for (int n : {1, 2, 17, 50, INT_MAX}) {
		const int k = std::min(50, n);
		auto vertex = [&](int x) { return x == 0 ? 0 : n - x; };
		OfflinePersistentUnionFind uf(n);
		std::vector<int> roots{uf.initial_root()}, answers;
		std::vector<std::vector<int>> versions(1, std::vector<int>(k));
		std::iota(versions.front().begin(), versions.front().end(), 0);
		for (int i = 0; i < 3000; ++i) {
			int j = rng() % roots.size(), a = rng() % k, b = rng() % k;
			auto labels = versions[j];
			int root = roots[j], size = std::count(labels.begin(), labels.end(), labels[a]);
			auto check = [&](int id, int value) {
				assert(id == int(answers.size()));
				answers.push_back(value);
			};
			switch (rng() % 7) {
			case 0:
				check(uf.query_same(root, vertex(a), vertex(b)), labels[a] == labels[b]);
				break;
			case 1:
				check(uf.query_size(root, vertex(a)), size);
				break;
			case 2:
				check(uf.query_leader(root, vertex(a)), vertex(labels[a]));
				break;
			case 3: {
				int components = n - k;
				for (int x = 0; x < k; ++x) components += labels[x] == x;
				check(uf.query_component_count(root), components);
				break;
			}
			default:
				roots.push_back(uf.merge(root, vertex(a), vertex(b)));
				assert(roots.back() == i + 1);
				if (size < std::count(labels.begin(), labels.end(), labels[b])) std::swap(a, b);
				const int from = labels[b], to = labels[a];
				std::replace(labels.begin(), labels.end(), from, to);
				versions.push_back(labels);
			}
			if (i % 257 == 0) assert(uf.solve() == answers);
		}
		assert(uf.solve() == answers);
	}
	OfflinePersistentUnionFind deep(100000);
	deep.reserve(200004);
	int root = deep.initial_root();
	for (int v = 1; v < 100000; ++v) {
		root = deep.merge(root, 0, v);
		root = deep.merge(root, v, 0);
	}
	assert(deep.solve().empty());
	deep.query_size(root, 99999);
	int other = deep.merge(deep.initial_root(), 1, 2);
	deep.query_size(other, 1);
	deep.query_same(other, 0, 99999);
	assert((deep.solve() == std::vector<int>{100000, 2, 0}));
}
