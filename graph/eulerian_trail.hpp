#ifndef EULERIAN_TRAIL_HPP
#define EULERIAN_TRAIL_HPP

#include "../components/assert.hpp"
#include <cstddef>
#include <limits>
#include <memory>
#include <optional>
#include <span>
#include <utility>
#include <vector>

template<bool Directed> class EulerianTrail {
	struct Slot { unsigned vertex; int value; };
	int n_;
	std::vector<std::pair<int, int>> edges_;
	void vertex([[maybe_unused]] int v) const { assert(0 <= v && v < n_); }

  public:
	struct Result { std::vector<int> vertices, edges; };
	explicit EulerianTrail(int n = 0) : n_(n) {
		assert(0 <= n && n < std::numeric_limits<int>::max());
	}
	EulerianTrail(int n, std::span<const std::pair<int, int>> edges) : EulerianTrail(n) {
		reserve(edges.size());
		for (auto [u, v] : edges) add_edge(u, v);
	}
	int size() const { return n_; }
	int edge_count() const { return static_cast<int>(edges_.size()); }
	void reserve(std::size_t m) {
		assert(m <= std::size_t(std::numeric_limits<int>::max() / 2));
		edges_.reserve(m);
	}
	int add_edge(int u, int v) {
		vertex(u), vertex(v);
		assert(edges_.size() < std::size_t(std::numeric_limits<int>::max() / 2));
		int id = edge_count();
		edges_.emplace_back(u, v);
		return id;
	}
	std::pair<int, int> get_edge(int id) const {
		assert(0 <= id && id < edge_count());
		return edges_[id];
	}
	const std::vector<std::pair<int, int>> &edges() const { return edges_; }
	void clear() { edges_.clear(); }
	std::optional<Result> solve(int start = -1) const {
		assert(start == -1 || (0 <= start && start < n_));
		const int m = edge_count();
		if (!m) {
			Result result;
			if (n_) result.vertices.push_back(start == -1 ? 0 : start);
			return result;
		}
		struct Index { unsigned base; int degree; };
		std::vector<Index> index(n_);
		for (auto [u, v] : edges_) {
			++index[u].degree;
			if constexpr (Directed) ++index[v].base;
			else ++index[v].degree;
		}
		int required = -1, finish = -1, active = -1;
		for (int v = 0; v < n_; ++v) {
			if (active == -1 && index[v].degree) active = v;
			if constexpr (Directed) {
				int balance = index[v].degree - int(index[v].base);
				if (balance == 1 && required == -1) required = v;
				else if (balance == -1 && finish == -1) finish = v;
				else if (balance != 0) return std::nullopt;
			} else if (index[v].degree & 1) {
				if (required == -1) required = v;
				else if (finish == -1) finish = v;
				else return std::nullopt;
			}
		}
		if ((required == -1) != (finish == -1)) return std::nullopt;
		if (start == -1) start = required == -1 ? active : required;
		if (required != -1 && start != required) {
			if constexpr (Directed) return std::nullopt;
			else if (start != finish) return std::nullopt;
		}
		if (!index[start].degree) return std::nullopt;
		std::unique_ptr<Slot[]> adjacency(new Slot[std::size_t(n_) + (Directed ? m : 2 * m)]);
		unsigned pos = 0;
		for (int v = 0; v < n_; ++v) {
			adjacency[pos] = {unsigned(v), index[v].degree};
			index[v].base = pos;
			pos += index[v].degree + 1;
		}
		for (int id = m; id--;) {
			auto [u, v] = edges_[id];
			auto &x = index[u], &y = index[v];
			adjacency[x.base + x.degree--] = {y.base, id};
			if constexpr (!Directed) adjacency[y.base + y.degree--] = {x.base, id};
		}
		std::vector<unsigned long long> used;
		if constexpr (!Directed) used.resize((m + 63) / 64);
		Result result{std::vector<int>(std::size_t(m) + 1), std::vector<int>(m)};
		unsigned current = index[start].base;
		int top = 0, edge_out = m;
		for (;;) {
			Slot *block = adjacency.get() + current;
			while (top != edge_out && block->value) {
				auto [to, id] = block[1];
				block[1] = block[block->value--];
				if constexpr (!Directed) {
					auto &word = used[id / 64];
					auto bit = 1ULL << (id % 64);
					if (word & bit) continue;
					word |= bit;
				}
				result.vertices[top] = int(current);
				result.edges[top++] = id;
				current = to;
				block = adjacency.get() + current;
			}
			result.vertices[edge_out] = int(block->vertex);
			if (top == edge_out) {
				for (int i = 0; i < top; ++i) result.vertices[i] = int(adjacency[unsigned(result.vertices[i])].vertex);
				return result;
			}
			if (top == 0) return std::nullopt;
			--top;
			current = unsigned(result.vertices[top]);
			result.edges[--edge_out] = result.edges[top];
#if defined(__GNUC__) || defined(__clang__)
			if (top >= 12) __builtin_prefetch(adjacency.get() + unsigned(result.vertices[top - 12]));
#endif
		}
	}
};

using DirectedEulerianTrail = EulerianTrail<true>;
using UndirectedEulerianTrail = EulerianTrail<false>;

#endif
