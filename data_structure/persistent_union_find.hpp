#ifndef PERSISTENT_UNION_FIND_HPP
#define PERSISTENT_UNION_FIND_HPP

#include "persistent_array.hpp"
#include "rollback_union_find.hpp"
#include "../components/union_find_groups.hpp"
#include <algorithm>
#include "../components/assert.hpp"
#include <cstddef>
#include <limits>
#include <utility>
#include <vector>

class PersistentUnionFind {
	PersistentArray<int> parent;

  public:
	struct root_type {
		PersistentArray<int>::root_type data = 0;
		int components = 0;
		bool operator==(const root_type &) const = default;
	};
  private:
	std::pair<int, int> leader_size(root_type root, int x) const {
		for (;;) {
			int p = parent.get(root.data, x);
			if (p < 0) return {x, p};
			x = p;
		}
	}
  public:
	explicit PersistentUnionFind(int n = 0) : parent(n, -1) {}
	int vertex_count() const { return parent.size(); }
	int size() const { return vertex_count(); }
	root_type initial_root() const { return {parent.initial_root(), vertex_count()}; }
	int leader(root_type root, int x) const { return leader_size(root, x).first; }
	bool same(root_type root, int a, int b) const { return leader(root, a) == leader(root, b); }
	int size(root_type root, int x) const { return -leader_size(root, x).second; }
	int component_count(root_type root) const { return root.components; }
	int count(root_type root) const { return component_count(root); }
	root_type merge(root_type root, int a, int b) {
		auto [u, x] = leader_size(root, a);
		auto [v, y] = leader_size(root, b);
		if (u == v) return root;
		if (x > y) { std::swap(u, v); std::swap(x, y); }
		root.data = parent.set_pair(root.data, u, x + y, v, u);
		--root.components;
		return root;
	}
	std::vector<std::vector<int>> groups(root_type root) const {
		return union_find_detail::groups(parent.to_vector(root.data), root.components, true);
	}
	void reserve(std::size_t count) { parent.reserve(count); }
	std::size_t node_count() const { return parent.node_count(); }
	std::size_t memory_usage() const { return parent.memory_usage(); }
};

class OfflinePersistentUnionFind {
	static constexpr int size_query = -1, leader_query = -2, count_query = -3;
	struct Operation { int parent, a, b, id; };
	int n_, queries_ = 0;
	std::vector<Operation> ops_{{0, 0, 0, -1}};

	void append(int root, int a, int b, int id) {
		assert(ops_.size() <= std::size_t(std::numeric_limits<int>::max()));
		assert(0 <= root && std::size_t(root) < ops_.size() && ops_[root].id == -1);
		assert(b == count_query || (0 <= a && a < n_));
		ops_.push_back({root, a, b, id});
	}
	int query(int root, int a, int b) {
		append(root, a, b, queries_);
		return queries_++;
	}
	std::vector<int> run(const std::vector<Operation> &ops, int n, const std::vector<int> &vertices) const {
		struct Link { int first, next; };
		std::vector<Link> links(ops.size());
		std::vector<int> answers(queries_);
		for (int i = int(ops.size() - 1); i > 0; --i) {
			auto [p, a, b, id] = ops[i];
			if (id == -1 && !links[i].first) continue;
			if (id >= 0 && b >= 0 && (!p || a == b)) {
				answers[id] = a == b;
				continue;
			}
			links[i].next = links[p].first;
			links[p].first = i;
		}
		RollbackUnionFind uf(n);
		uf.reserve(ops.size() - 1 - queries_);
		for (int v = links[0].first; v;) {
			const auto &op = ops[v];
			if (op.id == -1) {
				uf.merge(op.a, op.b);
				v = links[v].first;
				continue;
			}
			int &out = answers[op.id];
			if (op.b >= 0) out = uf.same(op.a, op.b);
			else if (op.b == size_query) out = uf.size(op.a);
			else if (op.b == count_query) out = n_ - n + uf.component_count();
			else {
				int u = uf.leader(op.a);
				out = vertices.empty() ? u : vertices[u];
			}
			while (!links[v].next) {
				v = ops[v].parent;
				if (!v) return answers;
				uf.undo();
			}
			v = links[v].next;
		}
		return answers;
	}

  public:
	explicit OfflinePersistentUnionFind(int n = 0) : n_(n) { assert(n >= 0); }
	void reserve(int operations) { assert(operations >= 0); ops_.reserve(std::size_t(operations) + 1); }
	int initial_root() const { return 0; }
	int merge(int root, int a, int b) {
		assert(0 <= b && b < n_);
		append(root, a, b, -1);
		return int(ops_.size() - 1);
	}
	int query_same(int root, int a, int b) {
		assert(0 <= b && b < n_);
		return query(root, a, b);
	}
	int query_size(int root, int v) { return query(root, v, size_query); }
	int query_leader(int root, int v) { return query(root, v, leader_query); }
	int query_component_count(int root) { return query(root, -1, count_query); }
	std::vector<int> solve() const {
		if (!queries_) return {};
		if (std::size_t(n_) <= 8 * ops_.size()) return run(ops_, n_, {});
		auto ops = ops_;
		std::vector<int> vertices;
		vertices.reserve(2 * ops.size());
		for (const auto &op : ops) {
			if (op.a >= 0) vertices.push_back(op.a);
			if (op.b >= 0) vertices.push_back(op.b);
		}
		std::sort(vertices.begin(), vertices.end());
		vertices.erase(std::unique(vertices.begin(), vertices.end()), vertices.end());
		auto index = [&](int x) { return int(std::lower_bound(vertices.begin(), vertices.end(), x) - vertices.begin()); };
		for (auto &op : ops) {
			if (op.a >= 0) op.a = index(op.a);
			if (op.b >= 0) op.b = index(op.b);
		}
		return run(ops, int(vertices.size()), vertices);
	}
};

#endif
