#ifndef KD_TREE_HPP
#define KD_TREE_HPP

#include "../components/d_ary_heap.hpp"
#include <algorithm>
#include <array>
#include <cassert>
#include <cmath>
#include <cstddef>
#include <cstdint>
#include <limits>
#include <optional>
#include <span>
#include <type_traits>
#include <utility>
#include <vector>

template<class T = std::int64_t, int Dimension = 2,
	class Distance = std::conditional_t<std::is_integral_v<T>, __int128_t, T>>
class KDTree {
	static_assert(Dimension > 0);
	static_assert(std::is_arithmetic_v<T> && !std::is_same_v<T, bool>);
	static_assert(!std::is_integral_v<T> || sizeof(T) <= 8);
	static_assert(std::numeric_limits<Distance>::is_bounded && !std::is_same_v<Distance, bool>);
	static_assert(std::numeric_limits<Distance>::is_integer == std::is_integral_v<T>);
	static_assert(std::numeric_limits<Distance>::is_integer ? sizeof(Distance) <= 16 :
		(std::is_floating_point_v<Distance> && std::numeric_limits<Distance>::digits >= std::numeric_limits<T>::digits));
  public:
	using point_type = std::array<T, Dimension>;
	using distance_type = Distance;
	struct neighbor_type {
		int index;
		Distance distance_squared;
		bool operator==(const neighbor_type&) const = default;
	};

  private:
	using Wide = std::conditional_t<std::is_integral_v<T>, std::conditional_t<(sizeof(T) < 8), std::int64_t, __int128_t>, Distance>;
	struct Entry { point_type point; int index; };
	struct Node { point_type lower, upper; int begin, end, minimum; std::uint32_t right = 0; };
	struct Less {
		bool operator()(const neighbor_type& a, const neighbor_type& b) const {
			return a.distance_squared < b.distance_squared || (a.distance_squared == b.distance_squared && a.index < b.index);
		}
	};
	using Heap = DaryHeap<neighbor_type, Less, 4>;
	std::vector<Entry> points_;
	std::vector<int> positions_;
	std::vector<Node> nodes_;
	int leaf_size_ = 16;
	static void check_point([[maybe_unused]] const point_type& point) {
		if constexpr (std::is_floating_point_v<T>)
			for ([[maybe_unused]] T value : point) assert(std::isfinite(value));
	}
	void check_exclude([[maybe_unused]] int exclude) const { assert(-1 <= exclude && exclude < size()); }
	static Distance square_difference(T a, T b) {
		Wide difference = Wide(a) - Wide(b);
		Distance value = Distance(difference);
		if constexpr (std::numeric_limits<Distance>::is_integer && sizeof(Distance) < sizeof(unsigned))
			return Distance(unsigned(value) * unsigned(value));
		return value * value;
	}
	static Distance distance(const point_type& a, const point_type& b) {
		Distance result = 0;
		for (int d = 0; d < Dimension; ++d) result += square_difference(a[d], b[d]);
		return result;
	}
	static Distance lower_bound(const Node& node, const point_type& query) {
		Distance result = 0;
		for (int d = 0; d < Dimension; ++d) {
			if (query[d] < node.lower[d]) result += square_difference(query[d], node.lower[d]);
			else if (node.upper[d] < query[d]) result += square_difference(query[d], node.upper[d]);
		}
		return result;
	}
	template<class Compare>
	static void partition_blocks(Entry*& left, Entry*& right, const Entry& pivot, Compare less) {
		while (left < right && less(*left, pivot)) ++left;
		while (left < right && !less(right[-1], pivot)) --right;
		constexpr int block = 64;
		unsigned char a[block], b[block];
		int na = 0, nb = 0;
		while (right - left >= 2 * block) {
			if (!na)
				for (int i = 0; i < block; ++i) a[na] = i, na += !less(left[i], pivot);
			if (!nb)
				for (int i = 0; i < block; ++i) b[nb] = i, nb += less(right[-1 - i], pivot);
			while (na && nb) std::iter_swap(left + a[--na], right - 1 - b[--nb]);
			if (!na) left += block;
			if (!nb) right -= block;
		}
	}
	template<class E, class Compare>
	static void select_nth(E* first, E* nth, E* last, Compare less, bool fallback = false) {
		std::int64_t budget = fallback ? 0 : 4LL * (last - first);
		while (last - first > 24) {
			auto n = last - first;
			E* pivot;
			if (budget >= n) {
				budget -= n;
				auto median = [&](E* a, E* b, E* c) {
					if (less(*b, *a)) std::swap(a, b);
					return less(*c, *b) ? (less(*c, *a) ? a : c) : b;
				};
				auto* mid = first + n / 2;
				if (n < 128) pivot = median(first, mid, last - 1);
				else {
					auto s = n / 8;
					pivot = median(median(first, first + s, first + 2 * s), median(mid - s, mid, mid + s),
						median(last - 1 - 2 * s, last - 1 - s, last - 1));
				}
			} else {
				budget = 0;
				auto* end = first;
				for (auto* p = first; last - p >= 5; p += 5) {
					std::sort(p, p + 5, less);
					std::iter_swap(end++, p + 2);
				}
				pivot = first + (end - first) / 2;
				select_nth(first, pivot, end, less, true);
			}
			std::iter_swap(first, pivot);
			auto* left = first + 1;
			auto* right = last;
			if constexpr (std::is_same_v<E, Entry>) partition_blocks(left, right, *first, less);
			auto* cut = std::partition(left, right, [&](const E& x) { return less(x, *first); }) - 1;
			std::iter_swap(first, cut);
			if (cut == nth) return;
			if (cut < nth) first = cut + 1;
			else last = cut;
		}
		std::nth_element(first, nth, last, less);
	}
	std::uint32_t construct(int begin, int end) {
		std::uint32_t id = std::uint32_t(nodes_.size());
		Node node{points_[begin].point, points_[begin].point, begin, end, points_[begin].index};
		for (int i = begin + 1; i < end; ++i) {
			node.minimum = std::min(node.minimum, points_[i].index);
			for (int d = 0; d < Dimension; ++d) {
				node.lower[d] = std::min(node.lower[d], points_[i].point[d]);
				node.upper[d] = std::max(node.upper[d], points_[i].point[d]);
			}
		}
		nodes_.push_back(node);
		if (end - begin <= leaf_size_) return id;
		int axis = 0;
		for (int d = 1; d < Dimension; ++d)
			if (Wide(node.upper[axis]) - Wide(node.lower[axis]) < Wide(node.upper[d]) - Wide(node.lower[d])) axis = d;
		int middle = begin + (end - begin) / 2;
		select_nth(points_.data() + begin, points_.data() + middle, points_.data() + end,
			[axis](const Entry& a, const Entry& b) {
				return a.point[axis] == b.point[axis] ? a.index < b.index : a.point[axis] < b.point[axis];
			});
		construct(begin, middle);
		nodes_[id].right = construct(middle, end);
		return id;
	}
	bool promising(Distance bound, std::uint32_t id, const neighbor_type& best) const {
		return Less{}({nodes_[id].minimum, bound}, best);
	}
	void nearest_node(std::uint32_t id, const point_type& query, int exclude, neighbor_type& best) const {
		const auto& node = nodes_[id];
		if (!node.right) {
			for (int i = node.begin; i < node.end; ++i) {
				const auto& point = points_[i];
				if (point.index == exclude) continue;
				neighbor_type candidate{point.index, distance(query, point.point)};
				if (Less{}(candidate, best)) best = candidate;
			}
			return;
		}
		if (node.lower == node.upper && node.minimum != exclude) {
			neighbor_type candidate{node.minimum, distance(query, node.lower)};
			if (Less{}(candidate, best)) best = candidate;
			return;
		}
		std::uint32_t first = id + 1, second = node.right;
		Distance a = lower_bound(nodes_[first], query), b = lower_bound(nodes_[second], query);
		if (Less{}({nodes_[second].minimum, b}, {nodes_[first].minimum, a})) std::swap(first, second), std::swap(a, b);
		if (promising(a, first, best)) nearest_node(first, query, exclude, best);
		if (promising(b, second, best)) nearest_node(second, query, exclude, best);
	}
	template<class Add, class Accept>
	void nearest_k_node(std::uint32_t id, const point_type& query, int exclude, const Accept& accept, Add& add) const {
		const auto& node = nodes_[id];
		if (!node.right) {
			for (int i = node.begin; i < node.end; ++i) {
				const auto& point = points_[i];
				if (point.index == exclude) continue;
				add({point.index, distance(query, point.point)});
			}
			return;
		}
		std::uint32_t first = id + 1, second = node.right;
		Distance a = lower_bound(nodes_[first], query), b = lower_bound(nodes_[second], query);
		if (Less{}({nodes_[second].minimum, b}, {nodes_[first].minimum, a})) std::swap(first, second), std::swap(a, b);
		if (accept({nodes_[first].minimum, a})) nearest_k_node(first, query, exclude, accept, add);
		if (accept({nodes_[second].minimum, b})) nearest_k_node(second, query, exclude, accept, add);
	}
	static bool nonempty_box(const point_type& lower, const point_type& upper) {
		for (int d = 0; d < Dimension; ++d) if (!(lower[d] < upper[d])) return false;
		return true;
	}
	template<bool Report, class F>
	int range_node(std::uint32_t id, const point_type& lower, const point_type& upper, F& visit) const {
		const auto& node = nodes_[id];
		bool inside = true;
		for (int d = 0; d < Dimension; ++d) {
			if (node.upper[d] < lower[d] || !(node.lower[d] < upper[d])) return 0;
			inside &= !(node.lower[d] < lower[d]) && node.upper[d] < upper[d];
		}
		if (inside) {
			if constexpr (Report) for (int i = node.begin; i < node.end; ++i) visit(points_[i].index);
			return node.end - node.begin;
		}
		if (node.right) return range_node<Report>(id + 1, lower, upper, visit) + range_node<Report>(node.right, lower, upper, visit);
		int count = 0;
		for (int i = node.begin; i < node.end; ++i) {
			bool found = true;
			for (int d = 0; d < Dimension; ++d)
				found &= !(points_[i].point[d] < lower[d]) && points_[i].point[d] < upper[d];
			if (found) {
				if constexpr (Report) visit(points_[i].index);
				++count;
			}
		}
		return count;
	}

  public:
	KDTree() = default;
	explicit KDTree(std::span<const point_type> points, int leaf_size = 16) { build(points, leaf_size); }
	void build(std::span<const point_type> points, int leaf_size = 16) {
		assert(points.size() <= std::size_t(std::numeric_limits<int>::max()) && leaf_size > 0);
		KDTree next;
		next.leaf_size_ = leaf_size;
		next.points_.reserve(points.size());
		for (int i = 0; i < int(points.size()); ++i) {
			check_point(points[i]);
			next.points_.push_back({points[i], i});
		}
		next.positions_.resize(points.size());
		if (!points.empty()) {
			next.nodes_.reserve(std::min(points.size() * 2, (points.size() / std::size_t(leaf_size) + 1) * 4));
			next.construct(0, int(points.size()));
			for (int i = 0; i < int(points.size()); ++i) next.positions_[next.points_[i].index] = i;
		}
		*this = std::move(next);
	}
	int size() const { return int(points_.size()); }
	bool empty() const { return points_.empty(); }
	int leaf_size() const { return leaf_size_; }
	const point_type& point(int index) const {
		assert(0 <= index && index < size());
		return points_[positions_[index]].point;
	}
	std::optional<neighbor_type> nearest(const point_type& query, int exclude = -1) const {
		check_point(query);
		check_exclude(exclude);
		if (empty() || (size() == 1 && exclude == 0)) return std::nullopt;
		neighbor_type best{std::numeric_limits<int>::max(), std::numeric_limits<Distance>::max()};
		nearest_node(0, query, exclude, best);
		return best;
	}
	std::vector<neighbor_type> k_nearest(const point_type& query, int k, int exclude = -1) const {
		assert(k >= 0);
		check_point(query);
		check_exclude(exclude);
		int available = size() - (exclude != -1);
		k = std::min(k, available);
		if (!k) return {};
		if (k == 1) return {*nearest(query, exclude)};
		std::vector<neighbor_type> result;
		if (k == available) {
			result.reserve(k);
			for (const auto& point : points_)
				if (point.index != exclude) result.push_back({point.index, distance(query, point.point)});
		} else if (k <= 32) {
			Heap heap;
			heap.reserve(k);
			auto accept = [&](neighbor_type bound) { return int(heap.size()) < k || Less{}(bound, heap.top()); };
			auto add = [&](neighbor_type candidate) {
				if (int(heap.size()) < k) heap.push(candidate);
				else if (Less{}(candidate, heap.top())) heap.replace_top(candidate);
			};
			nearest_k_node(0, query, exclude, accept, add);
			result = heap.values();
		} else {
			neighbor_type limit{std::numeric_limits<int>::max(), std::numeric_limits<Distance>::max()};
			auto capacity = std::min(std::size_t(available), std::size_t(k) * 2);
			result.reserve(capacity);
			auto trim = [&] {
				select_nth(result.data(), result.data() + k - 1, result.data() + result.size(), Less{});
				result.resize(k);
				limit = result.back();
			};
			auto accept = [&](neighbor_type bound) { return Less{}(bound, limit); };
			auto add = [&](neighbor_type candidate) {
				if (!accept(candidate)) return;
				result.push_back(candidate);
				if (int(result.size()) == k) limit = *std::max_element(result.begin(), result.end(), Less{});
				else if (result.size() == capacity) trim();
			};
			nearest_k_node(0, query, exclude, accept, add);
			if (int(result.size()) > k) trim();
		}
		std::sort(result.begin(), result.end(), Less{});
		return result;
	}
	int range_count(const point_type& lower, const point_type& upper) const {
		if (empty() || !nonempty_box(lower, upper)) return 0;
		auto visit = [](int) {};
		return range_node<false>(0, lower, upper, visit);
	}
	template<class F> void range_visit(const point_type& lower, const point_type& upper, F&& visit) const {
		if (!empty() && nonempty_box(lower, upper)) range_node<true>(0, lower, upper, visit);
	}
	std::vector<int> range_report(const point_type& lower, const point_type& upper) const {
		std::vector<int> result;
		range_visit(lower, upper, [&](int index) { result.push_back(index); });
		return result;
	}
};

#endif
