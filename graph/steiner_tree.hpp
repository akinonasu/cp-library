#ifndef STEINER_TREE_HPP
#define STEINER_TREE_HPP

#include "../components/compiler_features.hpp"
#include "../components/dijkstra_queue.hpp"
#include "../components/radix_sort.hpp"
#include "../components/undirected_csr.hpp"
#include "../data_structure/dsu.hpp"
#include <algorithm>
#include <bit>
#include "../components/assert.hpp"
#include <cstddef>
#include <cstdint>
#include <limits>
#include <optional>
#include <stdexcept>
#include <type_traits>
#include <utility>
#include <vector>

template<class Cost = std::int64_t, class Sum = Cost>
class SteinerTree {
	static_assert((std::numeric_limits<Cost>::is_integer || std::is_floating_point_v<Cost>) && !std::is_same_v<Cost, bool>);
	static_assert((std::numeric_limits<Sum>::is_integer || std::is_floating_point_v<Sum>) && !std::is_same_v<Sum, bool>);
	static_assert(std::numeric_limits<Cost>::is_integer == std::numeric_limits<Sum>::is_integer);
	static_assert(std::numeric_limits<Cost>::digits <= std::numeric_limits<Sum>::digits);
	int n_;

  public:
	struct Edge { int from, to; Cost cost; };
	struct Result { Sum cost = 0; std::vector<int> edges; };

  private:
	std::vector<Edge> edges_;
	template<bool Restore>
#if CP_GCC_X86
	[[gnu::optimize("O3")]]
#endif
	std::optional<Result> run(std::vector<int> terminals, Sum inf) const {
		assert(inf > 0);
		for ([[maybe_unused]] int v : terminals) assert(0 <= v && v < n_);
		if (terminals.size() >= 64 && terminals.size() >= std::size_t(n_) / 8) {
			std::vector<unsigned char> present(n_);
			for (int v : terminals) present[v] = 1;
			terminals.clear();
			for (int v = 0; v < n_; ++v) if (present[v]) terminals.push_back(v);
		} else {
			if (terminals.size() < 256) std::sort(terminals.begin(), terminals.end());
			else stable_radix_sort<11>(terminals, [](int v) { return unsigned(v); });
			terminals.erase(std::unique(terminals.begin(), terminals.end()), terminals.end());
		}
		if (terminals.size() <= 1) return Result{};
		int root = terminals.back();
		terminals.pop_back();
		auto graph = [&] {
			std::vector<std::pair<int, int>> endpoints;
			endpoints.reserve(edges_.size());
			for (const auto &e : edges_) endpoints.emplace_back(e.from, e.to);
			return UndirectedCSR(n_, endpoints);
		}();
		{
			std::vector<unsigned char> seen(n_);
			std::vector<int> work{root};
			seen[root] = 1;
			for (std::size_t i = 0; i < work.size(); ++i)
				for (auto [u, id] : graph[work[i]]) if (!seen[u] && Sum(edges_[id].cost) < inf) {
					seen[u] = 1, work.push_back(u);
				}
			for (int v : terminals) if (!seen[v]) return std::nullopt;
		}
		if (terminals.size() >= std::numeric_limits<int>::digits) throw std::length_error("SteinerTree terminals");
		int states = int(1U << terminals.size());
		constexpr std::size_t width = std::is_integral_v<Sum> && (sizeof(Sum) == 4 || sizeof(Sum) == 8) ? 64 / sizeof(Sum) : 1;
		const std::size_t stride = (std::size_t(n_) + width - 1) / width * width;
		if (stride > std::vector<Sum>().max_size() / states) throw std::length_error("SteinerTree states");
		std::size_t count = std::size_t(states) * stride;
		std::vector<Sum> dp(count, inf);
		bool dense = std::uint64_t(n_) * n_ <= 4 * std::uint64_t(edges_.size());
		const bool closure = std::numeric_limits<Sum>::is_integer && states >= n_ &&
			(std::uint64_t(n_) * n_ <= 16 * std::uint64_t(edges_.size()) ||
			 (n_ <= 384 && std::numeric_limits<Sum>::is_signed && sizeof(Sum) <= 8 &&
			  std::any_of(edges_.begin(), edges_.end(), [](const Edge &e) { return e.cost > 1; })));
		auto add = [&](Sum a, Sum b) -> Sum {
			if constexpr (std::numeric_limits<Sum>::is_integer) if (b >= inf - a) return inf;
			return a + b;
		};
		auto minimum = [&](Sum a, Sum b, Sum best) {
			if constexpr (std::numeric_limits<Sum>::is_integer && std::numeric_limits<Sum>::is_signed && sizeof(Sum) <= 8) {
				using U = std::conditional_t<sizeof(Sum) <= 4, std::uint32_t, std::uint64_t>;
				return Sum(std::min(U(best), U(a) + U(b)));
			} else return std::min(best, add(a, b));
		};
		std::vector<unsigned char> used(dense && !closure ? n_ : 0);
		std::vector<Sum> distance, source;
		if (closure) {
			auto square = std::size_t(n_) * stride;
			distance.assign(square, inf);
			source.resize(n_);
			for (int u = 0; u < n_; ++u) {
				auto row = std::size_t(u) * stride;
				distance[row + u] = 0;
				for (auto [v, id] : graph[u]) distance[row + v] = std::min(distance[row + v], Sum(edges_[id].cost));
			}
			for (int k = 0; k < n_; ++k) {
				auto via = std::size_t(k) * stride;
				for (int u = 0; u < n_; ++u) {
					auto row = std::size_t(u) * stride;
					Sum cost = distance[row + k];
					if (cost == inf) continue;
#if CP_GCC_X86
#pragma GCC ivdep
#endif
					for (std::size_t v = 0; v < stride; ++v)
						distance[row + v] = minimum(cost, distance[via + v], distance[row + v]);
				}
			}
		}
		shortest_path_detail::DistanceQueue<Sum> pending;
		for (int mask = 1; mask < states; ++mask) {
			std::size_t offset = std::size_t(mask) * stride;
			Sum *current = dp.data() + offset;
			if (std::has_single_bit(unsigned(mask))) current[terminals[std::countr_zero(unsigned(mask))]] = 0;
			else for (int part = (mask - 1) & mask; part > (mask ^ part); part = (part - 1) & mask) {
				const Sum *left = dp.data() + std::size_t(part) * stride;
				const Sum *right = dp.data() + std::size_t(mask ^ part) * stride;
#if CP_GCC_X86
#pragma GCC ivdep
#endif
				for (std::size_t v = 0; v < stride; ++v) current[v] = minimum(left[v], right[v], current[v]);
			}
			auto relax = [&](int v, Sum cost, auto push) {
				for (auto [u, id] : graph[v]) {
					Sum weight = Sum(edges_[id].cost);
					Sum next = add(cost, weight);
					if (next < current[u]) {
						current[u] = next;
						push(next, u);
					}
				}
			};
			if (closure) {
				std::copy_n(current, n_, source.data());
				for (int u = 0; u < n_; ++u) if (source[u] == current[u] && current[u] < inf) {
					Sum cost = current[u];
					const Sum *row = distance.data() + std::size_t(u) * stride;
#if CP_GCC_X86
#pragma GCC ivdep
#endif
					for (std::size_t v = 0; v < stride; ++v) current[v] = minimum(cost, row[v], current[v]);
				}
			} else if (dense) {
				std::fill(used.begin(), used.end(), 0);
				for (int iteration = 0; iteration < n_; ++iteration) {
					int v = -1;
					Sum cost = inf;
					for (int u = 0; u < n_; ++u) if (!used[u] && current[u] < cost) cost = current[u], v = u;
					if (v < 0 || (mask == states - 1 && cost >= current[root])) break;
					used[v] = 1;
					relax(v, cost, [](Sum, int) {});
				}
			} else {
				pending.restart();
				for (int v = 0; v < n_; ++v) if (current[v] < inf) pending.push(current[v], v);
				while (!pending.empty()) {
					auto [cost, v] = pending.pop();
					if (cost != current[v]) continue;
					if (mask == states - 1 && cost >= current[root]) break;
					relax(v, cost, [&](Sum next, int u) { pending.push(next, u); });
				}
			}
		}
		Sum answer = dp[std::size_t(states - 1) * stride + root];
		if (!(answer < inf)) return std::nullopt;
		Result result;
		result.cost = answer;
		if constexpr (Restore) {
			::dsu uf(n_);
			std::vector<int> parent(n_, -1), queue;
			std::vector<std::pair<int, int>> work{ {states - 1, root} };
			while (!work.empty()) {
				auto [mask, start] = work.back();
				work.pop_back();
				const Sum *current = dp.data() + std::size_t(mask) * stride;
				queue.clear();
				queue.push_back(start);
				parent[start] = -2;
				for (std::size_t head = 0;; ++head) {
					assert(head < queue.size());
					int v = queue[head];
					bool found = false;
					if (std::has_single_bit(unsigned(mask))) {
						found = v == terminals[std::countr_zero(unsigned(mask))];
					} else {
						for (int part = (mask - 1) & mask; part > (mask ^ part); part = (part - 1) & mask) {
							Sum a = dp[std::size_t(part) * stride + v], b = dp[std::size_t(mask ^ part) * stride + v];
							if (add(a, b) == current[v]) {
								found = true;
								work.emplace_back(part, v);
								work.emplace_back(mask ^ part, v);
								break;
							}
						}
					}
					if (found) {
						while (v != start) {
							int id = parent[v];
							const auto &e = edges_[id];
							if (!uf.same(e.from, e.to)) {
								uf.merge(e.from, e.to);
								result.edges.push_back(id);
							}
							v ^= e.from ^ e.to;
						}
						break;
					}
					for (auto [u, id] : graph[v]) if (parent[u] == -1) {
						Sum w = Sum(edges_[id].cost);
						if (add(current[u], w) == current[v]) {
							parent[u] = id;
							queue.push_back(u);
						}
					}
				}
				for (int v : queue) parent[v] = -1;
			}
		}
		return result;
	}

  public:
	explicit SteinerTree(int n = 0) : n_(n) { assert(0 <= n && n < std::numeric_limits<int>::max()); }
	int size() const { return n_; }
	int edge_count() const { return int(edges_.size()); }
	void reserve(std::size_t m) {
		assert(m <= std::size_t(std::numeric_limits<int>::max() / 2));
		edges_.reserve(m);
	}
	int add_edge(int u, int v, Cost cost) {
		assert(0 <= u && u < n_ && 0 <= v && v < n_ && cost >= 0);
		assert(edges_.size() < std::size_t(std::numeric_limits<int>::max() / 2));
		int id = edge_count();
		edges_.push_back({u, v, cost});
		return id;
	}
	Edge get_edge(int id) const { assert(0 <= id && id < edge_count()); return edges_[id]; }
	const std::vector<Edge> &edges() const { return edges_; }
	void clear() { edges_.clear(); }
	std::optional<Result> solve(std::vector<int> terminals, Sum inf = std::numeric_limits<Sum>::max()) const {
		return run<true>(std::move(terminals), inf);
	}
	std::optional<Sum> minimum_cost(std::vector<int> terminals, Sum inf = std::numeric_limits<Sum>::max()) const {
		auto result = run<false>(std::move(terminals), inf);
		if (!result) return std::nullopt;
		return result->cost;
	}
};

#endif
