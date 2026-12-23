#ifndef CP_GRAPH_INCREMENTAL_SCC_HPP
#define CP_GRAPH_INCREMENTAL_SCC_HPP

#include "../components/scc_core.hpp"
#include "../data_structure/dsu.hpp"
#include <algorithm>
#include "../components/assert.hpp"
#include <cstddef>
#include <cstdint>
#include <limits>
#include <memory>
#include <span>
#include <utility>
#include <vector>

namespace incremental_scc_detail {
struct Solver {
	struct Edge { int from, to, time; };
	struct Vertex {
		union { int begin, index; };
		union { int end, component; };
		int number;
	};
	struct Frame { int vertex, next, low; };
	std::vector<int> answer, renumber;
	std::vector<Vertex> vertices;
	std::vector<int> adjacency, path;
	std::vector<Frame> stack;

	int components(int n, std::span<const Edge> edges, int &size) {
		std::fill_n(vertices.begin(), n, Vertex{{0}, {0}, -1});
		for (auto e : edges) ++vertices[e.from].begin;
		int total = 0;
		for (int i = 0; i < n; ++i) vertices[i].end = vertices[i].begin = total += vertices[i].begin;
		for (auto e : edges) adjacency[--vertices[e.from].begin] = e.to;
		int tick = 0, count = 0;
		auto enter = [&](int u) {
			vertices[u].number = tick;
			path.push_back(u);
			stack.push_back({u, vertices[u].begin, tick++});
		};
		for (int root = 0; root < n; ++root) {
			if (vertices[root].number != -1) continue;
			if (vertices[root].begin == vertices[root].end) {
				vertices[root].number = n;
				vertices[root].index = 0;
				vertices[root].component = count++;
				continue;
			}
			enter(root);
			while (!stack.empty()) {
				auto &f = stack.back();
				int i = f.next, low = f.low;
				int end = vertices[f.vertex].end;
				for (; i < end; ++i) {
					int order = vertices[adjacency[i]].number;
					if (order < 0) break;
					low = std::min(low, order);
				}
				if (i < end) {
					f.next = i + 1;
					f.low = low;
					enter(adjacency[i]);
					continue;
				}
				int u = f.vertex;
				stack.pop_back();
				if (low == vertices[u].number) {
					const bool many = path.back() != u;
					int v;
					do {
						v = path.back();
						path.pop_back();
						vertices[v].number = n;
						vertices[v].index = size;
						size += many;
						vertices[v].component = count;
					} while (v != u);
					++count;
				}
				if (!stack.empty()) stack.back().low = std::min(stack.back().low, low);
			}
		}
		return count;
	}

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

	void cycles(std::span<const Edge> edges) {
		for (int i = 0; i < int(edges.size()); ++i) renumber[edges[i].from] = i;
		for (int i = int(edges.size()) - 1; i >= 0; --i) {
			int v = edges[i].from;
			while (renumber[v] != -1) {
				auto e = edges[renumber[v]];
				renumber[v] = -1;
				answer[e.time] = edges[i].time;
				v = e.to;
			}
		}
	}

	void solve(int n, std::span<Edge> edges, Edge *scratch, int lo) {
		while (!edges.empty()) {
			const int hi = edges.back().time;
			lo = std::max(lo, edges.front().time);
			if (hi <= lo) {
				for (auto e : edges) answer[e.time] = lo;
				return;
			}
			if (std::size_t(n) > 2 * edges.size()) n = compress(edges);
			if (edges.size() <= 32) return small(n, edges, lo);
			const int mid = lo + (hi - lo) / 2;
			auto end = std::upper_bound(edges.begin(), edges.end(), mid, [](int t, const Edge &e) { return t < e.time; });
			auto prefix = edges.first(end - edges.begin());
			int size = 0;
			int count = prefix.size() < 2 ? n : components(n, prefix, size);
			if (count == n) {
				lo = mid + 1;
				continue;
			}
			int left = 0, right = 0;
			for (auto e : prefix) {
				const auto &a = vertices[e.from], &b = vertices[e.to];
				edges[left] = {a.index, b.index, e.time};
				scratch[right] = {a.component, b.component, e.time};
				left += a.component == b.component;
				right += a.component != b.component;
			}
			for (auto e : edges.subspan(prefix.size())) {
				int a = vertices[e.from].component, b = vertices[e.to].component;
				if (a != b) scratch[right++] = {a, b, e.time};
				else answer[e.time] = e.time;
			}
			if (left == size) cycles(edges.first(left));
			else solve(size, edges.first(left), scratch + right, lo);
			Edge *spare = edges.data();
			edges = std::span<Edge>(scratch, right);
			scratch = spare;
			n = count;
			lo = mid + 1;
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
			cycles(active);
			return std::move(answer);
		}
		vertices.resize(size);
		adjacency.resize(active.size());
		path.reserve(size);
		stack.reserve(size);
		auto scratch = std::make_unique_for_overwrite<Edge[]>(active.size());
		solve(size, active, scratch.get(), 0);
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
