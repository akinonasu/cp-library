#ifndef CP_GRAPH_INCREMENTAL_SCC_HPP
#define CP_GRAPH_INCREMENTAL_SCC_HPP

#include "../components/scc_core.hpp"
#include "../data_structure/dsu.hpp"
#include <algorithm>
#include <cassert>
#include <cstddef>
#include <cstdint>
#include <limits>
#include <span>
#include <utility>
#include <vector>

namespace incremental_scc_detail {
struct Solver {
	struct Edge { int from, to, time; };
	std::vector<int> answer, renumber;
	std::vector<std::pair<int, int>> prefix;
	std::vector<Edge> right;

	int compress(std::span<Edge> edges) {
		for (auto e : edges) renumber[e.from] = renumber[e.to] = -1;
		int count = 0;
		for (auto &e : edges) {
			if (renumber[e.from] < 0) renumber[e.from] = count++;
			if (renumber[e.to] < 0) renumber[e.to] = count++;
			e.from = renumber[e.from];
			e.to = renumber[e.to];
		}
		return count;
	}

	void small(int n, std::span<Edge> edges, int lo) {
		std::uint64_t reach[64];
		for (int i = 0; i < n; ++i) reach[i] = std::uint64_t(1) << i;
		for (auto e : edges) {
			const auto bit = std::uint64_t(1) << e.from;
			for (int i = 0; i < n; ++i) if (reach[i] & bit) reach[i] |= reach[e.to];
			if (!(reach[e.to] & bit)) continue;
			for (auto a : edges) {
				if (a.time > e.time) break;
				if ((reach[a.to] >> a.from) & 1) answer[a.time] = std::min(answer[a.time], std::max(lo, e.time));
			}
		}
	}

	void solve(int n, std::span<Edge> edges, int lo) {
		while (!edges.empty()) {
			const int hi = edges.back().time;
			if (hi <= lo) {
				for (auto e : edges) answer[e.time] = lo;
				return;
			}
			if (std::size_t(n) > 2 * edges.size()) n = compress(edges);
			if (edges.size() <= 32) return small(n, edges, lo);
			const int mid = lo + (hi - lo) / 2;
			prefix.clear();
			for (auto e : edges) {
				if (e.time > mid) break;
				prefix.emplace_back(e.from, e.to);
			}
			if (prefix.size() < 2) {
				lo = mid + 1;
				continue;
			}
			int left = 0;
			{
				auto [count, id] = scc_detail::ids(n, prefix);
				if (count == n) {
					lo = mid + 1;
					continue;
				}
				right.clear();
				for (auto e : edges) {
					const int a = id[e.from], b = id[e.to];
					if (a != b) right.push_back({a, b, e.time});
					else if (e.time <= mid) edges[left++] = e;
					else answer[e.time] = e.time;
				}
				n = count;
			}
			const auto tail = edges.subspan(left, right.size());
			std::copy(right.begin(), right.end(), tail.begin());
			auto first = edges.first(left);
			solve(compress(first), first, lo);
			lo = mid + 1;
			edges = tail;
		}
	}

	std::vector<int> run(int n, std::span<const std::pair<int, int>> edges) {
		assert(n >= 0 && edges.size() <= std::size_t(std::numeric_limits<int>::max()));
		const int m = int(edges.size());
		if (!m) return {};
		const auto [count, id] = scc_detail::ids(n, edges);
		if (count == 1 && m == n) return std::vector<int>(m, m - 1);
		answer.assign(m, m);
		std::vector<Edge> active;
		if (count < n) active.reserve(std::min<std::size_t>(m, 2 * std::size_t(n - count)));
		for (int i = 0; i < m; ++i) {
			auto [a, b] = edges[i];
			if (a == b) answer[i] = i;
			else if (id[a] == id[b]) active.push_back({a, b, i});
		}
		if (active.empty()) return std::move(answer);
		renumber.resize(n);
		const int size = compress(active);
		if (active.size() == std::size_t(size)) {
			for (auto e : active) renumber[id[edges[e.time].first]] = e.time;
			for (auto e : active) answer[e.time] = renumber[id[edges[e.time].first]];
			return std::move(answer);
		}
		prefix.reserve(active.size());
		right.reserve(active.size());
		solve(size, active, 0);
		return std::move(answer);
	}
};
}

[[nodiscard]] inline std::vector<int> incremental_scc(int n, std::span<const std::pair<int, int>> edges) {
	return incremental_scc_detail::Solver{}.run(n, edges);
}

template<class Emit>
void incremental_scc_merges(int n, std::span<const std::pair<int, int>> edges, Emit emit) {
	auto next = incremental_scc(n, edges);
	const int m = int(edges.size());
	std::vector<int> head(m, -1);
	for (int i = 0; i < m; ++i) if (next[i] < m && edges[i].first != edges[i].second) {
		int time = next[i];
		next[i] = head[time];
		head[time] = i;
	}
	dsu sets(n);
	for (int t = 0; t < m; ++t) for (int i = head[t]; i >= 0; i = next[i]) {
		int x = sets.leader(edges[i].first), y = sets.leader(edges[i].second);
		if (x == y) continue;
		if (sets.merge(x, y) == y) std::swap(x, y);
		emit(t, x, y);
	}
}

class IncrementalSCC {
	struct Vertex {
		int leader, start, size, out, in;
	};
	struct Edge {
		int from, to, out, in;
	};
	std::vector<Vertex> vertices_;
	std::vector<Edge> edges_;
	std::vector<int> order_, work_;
	std::vector<unsigned char> mark_;
	int count_, additions_ = 0;

	template<bool Reverse>
	int search(int source, int limit) {
		int tail = 1, total = 0;
		work_[0] = source;
		mark_[source] = Reverse ? 2 : 1;
		for (int head = 0; head < tail; ++head) {
			const auto &v = vertices_[work_[head]];
			total += v.size;
			for (int j = v.start; j < v.start + v.size; ++j) {
				const auto &u = vertices_[order_[j]];
				for (int i = Reverse ? u.in : u.out; i >= 0;) {
					const auto &e = edges_[i];
					int w = vertices_[Reverse ? e.from : e.to].leader;
					i = Reverse ? e.in : e.out;
					if (mark_[w] != (Reverse ? 1 : 0) || vertices_[w].start > limit) continue;
					mark_[w] = Reverse ? 2 : 1;
					work_[tail++] = w;
				}
			}
		}
		return total;
	}

	bool reorder(int a, int b) {
		const int l = vertices_[b].start, r = vertices_[a].start + vertices_[a].size;
		const int forward = search<false>(b, vertices_[a].start);
		const int merged = mark_[a] ? search<true>(a, vertices_[a].start) : 0;
		int cursor[] = {l, r - forward + merged, r - forward};
		for (int i = l; i < r;) {
			int c = vertices_[order_[i]].leader;
			int flag = mark_[c], length = vertices_[c].size;
			mark_[c] = 0;
			int &dest = cursor[flag];
			std::copy_n(order_.data() + i, length, work_.data() + dest);
			if (flag == 2) {
				count_ -= c != a;
				for (int j = i; j < i + length; ++j) vertices_[order_[j]].leader = a;
			} else vertices_[c].start = dest;
			dest += length;
			i += length;
		}
		std::copy(work_.begin() + l, work_.begin() + r, order_.begin() + l);
		if (!merged) return false;
		vertices_[a].start = r - forward;
		vertices_[a].size = merged;
		return true;
	}

  public:
	explicit IncrementalSCC(int n = 0) : count_(n) {
		assert(n >= 0);
		vertices_.reserve(n);
		order_.resize(n);
		work_.resize(n);
		mark_.resize(n);
		for (int i = 0; i < n; ++i) {
			vertices_.push_back({i, i, 1, -1, -1});
			order_[i] = i;
		}
	}
	int size() const { return int(vertices_.size()); }
	int edge_count() const { return additions_; }
	int component_count() const { return count_; }
	void reserve(std::size_t m) {
		assert(m <= std::size_t(std::numeric_limits<int>::max()));
		edges_.reserve(m);
	}
	int leader(int v) const {
		assert(0 <= v && v < size());
		return vertices_[v].leader;
	}
	bool same(int a, int b) const { return leader(a) == leader(b); }
	int component_size(int v) const { return vertices_[leader(v)].size; }
	bool add_edge(int from, int to) {
		assert(additions_ < std::numeric_limits<int>::max());
		++additions_;
		int a = leader(from), b = leader(to);
		if (a == b) return false;
		if (vertices_[a].start > vertices_[b].start && reorder(a, b)) return true;
		auto &out = vertices_[from].out, &in = vertices_[to].in;
		edges_.push_back({from, to, out, in});
		out = in = int(edges_.size()) - 1;
		return false;
	}
};

#endif
