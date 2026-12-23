#ifndef CP_LIBRARY_DSU_HPP
#define CP_LIBRARY_DSU_HPP

#include "../components/union_find_groups.hpp"
#include "../components/assert.hpp"
#include <utility>
#include <vector>

class dsu {
	std::vector<int> parent_;
	int count_ = 0;

  public:
	dsu() = default;
	explicit dsu(int n) : count_(n) {
		assert(n >= 0);
		parent_.assign(n, -1);
	}
	[[nodiscard]] int leader(int v) {
		assert(0 <= v && v < static_cast<int>(parent_.size()));
		while (parent_[v] >= 0) {
			int p = parent_[v];
			if (parent_[p] < 0) return p;
			v = parent_[v] = parent_[p];
		}
		return v;
	}
	int merge(int a, int b) {
		a = leader(a), b = leader(b);
		if (a == b) return a;
		if (parent_[a] > parent_[b]) std::swap(a, b);
		parent_[a] += parent_[b];
		parent_[b] = a;
		--count_;
		return a;
	}
	[[nodiscard]] bool same(int a, int b) { return leader(a) == leader(b); }
	[[nodiscard]] int size(int v) { return -parent_[leader(v)]; }
	[[nodiscard]] std::vector<std::vector<int>> groups() {
		return union_find_detail::groups(parent_, count_, true);
	}
};

#endif
