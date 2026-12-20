#ifndef KRUSKAL_HPP
#define KRUSKAL_HPP

#include "../data_structure/dsu.hpp"
#include "../components/integer_arithmetic.hpp"
#include "../components/radix_sort.hpp"
#include <algorithm>
#include <cassert>
#include <cstddef>
#include <cstdint>
#include <limits>
#include <stdexcept>
#include <type_traits>
#include <vector>

template<class Cost = std::int64_t, class Sum = Cost>
class Kruskal {
	static_assert((std::numeric_limits<Cost>::is_integer || std::is_floating_point_v<Cost>) && !std::is_same_v<Cost, bool>);
	static_assert((std::numeric_limits<Sum>::is_integer || std::is_floating_point_v<Sum>) && !std::is_same_v<Sum, bool>);
	static_assert(std::numeric_limits<Cost>::is_integer == std::numeric_limits<Sum>::is_integer);
	static_assert(std::numeric_limits<Cost>::digits <= std::numeric_limits<Sum>::digits);
	static_assert(!std::numeric_limits<Cost>::is_signed || std::numeric_limits<Sum>::is_signed);
	int n_;

  public:
	struct Edge { int from, to; Cost cost; };
	struct Result {
		Sum cost = 0;
		std::vector<int> edges;
		int components = 0;
		bool connected() const { return components <= 1; }
	};

  private:
	std::vector<Edge> edges_;
	static void add_cost(Sum &sum, const Cost &value) {
		if constexpr (integer_arithmetic_detail::integer<Sum>) sum = integer_arithmetic_detail::add(sum, Sum(value));
		else {
			Sum weight(value);
			if constexpr (std::numeric_limits<Sum>::is_integer && std::numeric_limits<Sum>::is_bounded) {
				if ((weight > 0 && sum > std::numeric_limits<Sum>::max() - weight) ||
					(weight < 0 && sum < std::numeric_limits<Sum>::lowest() - weight))
					throw std::overflow_error("Kruskal cost");
			}
			sum += weight;
		}
	}

  public:
	explicit Kruskal(int n = 0) : n_(n) { assert(n >= 0); }
	int size() const { return n_; }
	int edge_count() const { return static_cast<int>(edges_.size()); }
	void reserve(std::size_t m) {
		assert(m <= std::size_t(std::numeric_limits<int>::max()));
		edges_.reserve(m);
	}
	int add_edge(int u, int v, Cost cost) {
		assert(0 <= u && u < n_ && 0 <= v && v < n_);
		assert(edges_.size() < std::size_t(std::numeric_limits<int>::max()));
		if constexpr (std::is_floating_point_v<Cost>) assert(cost == cost);
		int id = edge_count();
		edges_.push_back({u, v, cost});
		return id;
	}
	Edge get_edge(int id) const {
		assert(0 <= id && id < edge_count());
		return edges_[id];
	}
	const std::vector<Edge> &edges() const { return edges_; }
	void clear() { edges_.clear(); }
	Result solve() const {
		std::vector<int> order;
		order.reserve(edges_.size());
		for (int id = 0; id < edge_count(); ++id) if (edges_[id].from != edges_[id].to) order.push_back(id);
		auto compare = [&](int a, int b) {
			if (edges_[a].cost < edges_[b].cost) return true;
			if (edges_[b].cost < edges_[a].cost) return false;
			return a < b;
		};
		if constexpr (std::is_integral_v<Cost> && sizeof(Cost) <= sizeof(std::uint64_t)) {
			if (order.size() < 256) std::sort(order.begin(), order.end(), compare);
			else if (std::is_sorted(order.begin(), order.end(), [&](int a, int b) { return edges_[b].cost < edges_[a].cost; })) {
				std::reverse(order.begin(), order.end());
				for (std::size_t first = 0; first < order.size();) {
					std::size_t last = first + 1;
					while (last < order.size() && edges_[order[first]].cost == edges_[order[last]].cost) ++last;
					std::reverse(order.begin() + first, order.begin() + last);
					first = last;
				}
			} else {
				using Key = std::make_unsigned_t<Cost>;
				auto sort_key = [&](int id) {
					Key key = static_cast<Key>(edges_[id].cost);
					if constexpr (std::is_signed_v<Cost>) key ^= Key(1) << (std::numeric_limits<Key>::digits - 1);
					return key;
				};
				if (sizeof(Cost) >= 4 && order.size() >= 65536) stable_radix_sort<11>(order, sort_key);
				else stable_radix_sort(order, sort_key);
			}
		} else std::sort(order.begin(), order.end(), compare);
		::dsu uf(n_);
		Result result;
		result.components = n_;
		result.edges.reserve(std::min(order.size(), std::size_t(n_ ? n_ - 1 : 0)));
		for (int id : order) {
			const auto &e = edges_[id];
			int u = uf.leader(e.from), v = uf.leader(e.to);
			if (u == v) continue;
			add_cost(result.cost, e.cost);
			uf.merge(u, v);
			result.edges.push_back(id);
			if (--result.components == 1) break;
		}
		return result;
	}
};

#endif
