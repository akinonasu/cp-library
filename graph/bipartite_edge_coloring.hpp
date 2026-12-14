#ifndef BIPARTITE_EDGE_COLORING_HPP
#define BIPARTITE_EDGE_COLORING_HPP

#include <algorithm>
#include <bit>
#include <cassert>
#include <cstddef>
#include <cstdint>
#include <limits>
#include <numeric>
#include <span>
#include <stdexcept>
#include <utility>
#include <vector>

class BipartiteEdgeColoring {
	using Edge = std::pair<int, int>;
	int l_, r_;
	std::vector<Edge> edges_;

	void paths(std::vector<int>& dl, std::vector<int>& dr, std::vector<int>& color) const {
		std::fill(dl.begin(), dl.end(), 0);
		std::fill(dr.begin(), dr.end(), 0);
		for (int i = 0; i < edge_count(); ++i) {
			auto [u, v] = edges_[i];
			dl[u] ^= i + 1, dr[v] ^= i + 1;
		}
		std::fill(color.begin(), color.end(), -1);
		for (int i = 0; i < edge_count(); ++i) if (color[i] < 0) {
			color[i] = 0;
			for (bool left : {true, false}) {
				int e = i;
				for (;;) {
					auto [u, v] = edges_[e];
					int f = ((left ? dl[u] : dr[v]) ^ (e + 1)) - 1;
					if (f == -1 || color[f] >= 0) break;
					color[f] = color[e] ^ 1;
					e = f, left = !left;
				}
			}
		}
	}

	struct Regular {
		int n;
		std::vector<Edge> edges, next;
		std::vector<int> left, right, tmp;

		static int group(std::vector<int>& degree, int d, std::vector<int>& sum) {
			sum.push_back(0);
			for (int& x : degree) {
				if (sum.back() > d - x) sum.push_back(0);
				sum.back() += x;
				x = int(sum.size()) - 1;
			}
			return int(sum.size());
		}

		Regular(const std::vector<Edge>& input, int d, std::vector<int> dl, std::vector<int> dr) {
			n = std::max(group(dl, d, left), group(dr, d, right));
			const std::size_t m = std::size_t(n) * d;
			if (m + n > std::size_t(std::numeric_limits<int>::max())) throw std::length_error("BipartiteEdgeColoring");
			left.resize(n), right.resize(n);
			edges.reserve(m);
			for (auto [u, v] : input) edges.emplace_back(dl[u], dr[v]);
			for (int u = 0, v = 0; edges.size() < m;) {
				while (left[u] == d) ++u;
				while (right[v] == d) ++v;
				int count = d - std::max(left[u], right[v]);
				left[u] += count, right[v] += count;
				edges.insert(edges.end(), count, Edge{u, v});
			}
		}

		bool greedy(int d, std::vector<int>& color) {
			const int blocks = (d - 1) / 64 + 1;
			const int offset = n * blocks;
			std::vector<std::uint64_t> free(2 * offset, ~std::uint64_t(0));
			if (d % 64) {
				const auto mask = (std::uint64_t(1) << (d % 64)) - 1;
				for (int i = blocks - 1; i < 2 * offset; i += blocks) free[i] = mask;
			}
			std::vector<int> at(2 * n), incident(2 * edges.size(), -1);
			std::uint64_t budget = 4 * std::uint64_t(edges.size());
			for (int id = 0; id < int(color.size()); ++id) {
				auto [u, v] = edges[id];
				v += n;
				const int a = u * blocks, b = v * blocks;
				while (!free[a + at[u]]) {
					if (!budget--) return false;
					++at[u];
				}
				while (!free[b + at[v]]) {
					if (!budget--) return false;
					++at[v];
				}
				int j = std::max(at[u], at[v]);
				while (j < blocks && !(free[a + j] & free[b + j])) {
					if (!budget--) return false;
					++j;
				}
				int c;
				if (j < blocks) {
					c = 64 * j + std::countr_zero(free[a + j] & free[b + j]);
					free[a + j] ^= std::uint64_t(1) << (c % 64);
					incident[std::size_t(u) * d + c] = id;
				} else {
					c = 64 * at[v] + std::countr_zero(free[b + at[v]]);
					int y = 64 * at[u] + std::countr_zero(free[a + at[u]]);
					int x = c, prev = id;
					for (;;) {
						if (!budget--) return false;
						auto row = incident.data() + std::size_t(u) * d;
						int next_id = row[x];
						row[x] = prev, row[y] = next_id;
						if (prev == id || next_id == -1) free[u * blocks + y / 64] ^= std::uint64_t(1) << (y % 64);
						if (next_id == -1) {
							free[u * blocks + x / 64] ^= std::uint64_t(1) << (x % 64);
							at[u] = std::min(at[u], y / 64);
							break;
						}
						color[next_id] = y;
						u = u < n ? n + edges[next_id].second : edges[next_id].first;
						prev = next_id;
						std::swap(x, y);
					}
				}
				free[b + c / 64] ^= std::uint64_t(1) << (c % 64);
				incident[std::size_t(v) * d + c] = id;
				color[id] = c;
			}
			return true;
		}

		void init() {
			const std::size_t m = edges.size();
			std::fill(left.begin(), left.end(), -1);
			std::fill(right.begin(), right.end(), -1);
			next.resize(m + n);
			tmp.resize(m);
		}

		template<bool odd>
		int split(std::span<int> ids) {
			for (int e : ids) {
				auto [u, v] = edges[e];
				int& a = left[u];
				int& b = right[v];
				if (a == -1) a = e;
				else next[e].first = a, next[a].first = e, a = -1;
				if (b == -1) b = e;
				else next[e].second = b, next[b].second = e, b = -1;
			}
			const int m = int(edges.size());
			if constexpr (odd) {
				for (int i = 0; i < n; ++i) if (left[i] >= 0) {
					int a = left[i], b = right[i];
					assert(b >= 0);
					next[m + i] = {a, b};
					next[a].first = next[b].second = m + i;
					left[i] = right[i] = -1;
				}
			}
			int lo = 0, hi = int(ids.size());
			for (int start : ids) if (next[start].first != -1) {
				int e = start;
				do {
					int f = next[e].first;
					if (!odd || e < m) tmp[lo++] = e;
					if (!odd || f < m) tmp[--hi] = f;
					next[e].first = next[f].first = -1;
					e = next[f].second;
				} while (e != start);
			}
			assert(lo == hi);
			if (odd && lo < int(ids.size()) - lo) {
				std::reverse_copy(tmp.begin(), tmp.begin() + ids.size(), ids.begin());
				return int(ids.size()) - lo;
			}
			std::copy_n(tmp.begin(), ids.size(), ids.begin());
			return lo;
		}

		bool try_matching(std::span<int> ids, int d) {
			std::fill(left.begin(), left.end(), 0);
			for (int id : ids) {
				int u = edges[id].first;
				tmp[u * d + left[u]++] = id;
			}
			std::fill(left.begin(), left.end(), -1);
			for (int p = 0; p < int(ids.size()); p += d) {
				if (d == 3 && edges[tmp[p + 1]] == edges[tmp[p + 2]]) std::swap(tmp[p], tmp[p + 2]);
				for (int j = 0; j < d; ++j)
					next[p + j] = {edges[tmp[p + j]].second, j + 1 < d ? p + j + 1 : p};
			}
			std::uint64_t budget = 12 * std::uint64_t(ids.size());
			for (int p = 0; p < int(ids.size()); p += d) {
				int e = p;
				while (right[next[e].first] >= 0 && e + 1 < p + d) ++e;
				while (budget) {
					--budget;
					auto [v, successor] = next[e];
					e = std::exchange(right[v], successor);
					if (e == -1) break;
				}
				if (!budget) break;
			}
			if (budget) {
				int lo = 0, hi = n;
				for (int i = 0; i < int(ids.size()); ++i)
					ids[right[next[i].first] == next[i].second ? lo++ : hi++] = tmp[i];
			}
			std::fill(right.begin(), right.end(), -1);
			return budget != 0;
		}

		void take_matching(std::span<int> ids, int d) {
			if (try_matching(ids, d)) return;
			unsigned power = std::bit_ceil(unsigned(ids.size()));
			unsigned copies = power / unsigned(d);
			std::size_t selected = 0;
			for (; power > 1; power >>= 1, copies >>= 1) {
				if (copies & 1) selected += split<true>(ids.subspan(selected));
				else if (selected) selected = split<true>(ids.first(selected));
			}
			assert(selected == std::size_t(n));
		}

		void divide(std::span<int> ids, int d) {
			if (d == 1) return;
			if (d & 1) {
				take_matching(ids, d);
				ids = ids.subspan(n);
				--d;
			}
			split<false>(ids);
			divide(ids.first(ids.size() / 2), d / 2);
			const int last = int(std::bit_floor(unsigned(d)));
			const int used = last == d ? d / 2 : d - last;
			divide(ids.subspan(std::size_t(used) * n), d - used);
		}

		void solve(int d, std::vector<int>& color) {
			if (d != 3 && greedy(d, color)) return;
			init();
			std::vector<int> ids(edges.size());
			std::iota(ids.begin(), ids.end(), 0);
			divide(ids, d);
			for (int c = 0, pos = 0; c < d; ++c)
				for (int i = 0; i < n; ++i) {
					int id = ids[pos++];
					if (id < int(color.size())) color[id] = c;
				}
		}
	};

public:
	explicit BipartiteEdgeColoring(int l, int r) : l_(l), r_(r) { assert(l >= 0 && r >= 0); }
	int left_size() const { return l_; }
	int right_size() const { return r_; }
	int edge_count() const { return int(edges_.size()); }
	void reserve(std::size_t m) { assert(m <= std::size_t(std::numeric_limits<int>::max())); edges_.reserve(m); }
	int add_edge(int u, int v) {
		assert(0 <= u && u < l_ && 0 <= v && v < r_ && edge_count() < std::numeric_limits<int>::max());
		int id = edge_count();
		edges_.emplace_back(u, v);
		return id;
	}
	std::pair<int, int> get_edge(int id) const { assert(0 <= id && id < edge_count()); return edges_[id]; }

	[[nodiscard]] std::pair<int, std::vector<int>> solve() const {
		if (edges_.empty()) return {};
		std::vector<int> dl(l_), dr(r_), color(edges_.size());
		int d = 0;
		for (auto [u, v] : edges_) d = std::max({d, ++dl[u], ++dr[v]});
		if (d == edge_count()) std::iota(color.begin(), color.end(), 0);
		else if (d == 2) paths(dl, dr, color);
		else if (d > 2) Regular(edges_, d, std::move(dl), std::move(dr)).solve(d, color);
		return {d, std::move(color)};
	}
};

#endif
