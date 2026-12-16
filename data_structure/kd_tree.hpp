#ifndef KD_TREE_HPP
#define KD_TREE_HPP

#include "../components/d_ary_heap.hpp"
#include "../components/radix_sort.hpp"
#include <algorithm>
#include <array>
#include <cassert>
#include <cmath>
#include <cstddef>
#include <cstdint>
#include <limits>
#include <numeric>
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
	static constexpr int local_size = 256, sample_step = local_size / 4;
	std::vector<std::uint32_t> local_roots_;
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
	template<class Predicate>
	static Entry* partition_points(Entry* first, Entry* last, Predicate take) {
		if (last - first >= 128) {
			while (first != last && take(*first)) ++first;
			while (first != last && !take(last[-1])) --last;
		}
		for (auto* p = first; p < last; ++p) {
			bool left = take(*p);
			std::iter_swap(left ? first : p, p);
			first += left;
		}
		return first;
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
			auto before = [&](const E& x) { return less(x, *first); };
			E* cut;
			if constexpr (std::is_same_v<E, Entry>) cut = partition_points(first + 1, last, before) - 1;
			else cut = std::partition(first + 1, last, before) - 1;
			std::iter_swap(first, cut);
			if (cut == nth) return;
			if (cut < nth) first = cut + 1;
			else last = cut;
		}
		std::nth_element(first, nth, last, less);
	}
	std::uint32_t construct(int begin, int end, bool index_subtree = true) {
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
		const int count = end - begin;
		const bool uniform = node.lower == node.upper;
		if (index_subtree && (count <= local_size || uniform) && !local_roots_.empty()) {
			auto i = (std::size_t(begin) + sample_step - 1) / sample_step;
			for (; i * sample_step < std::size_t(end); ++i) local_roots_[i] = id;
			index_subtree = false;
		}
		if (count <= leaf_size_) return id;
		Entry* first = points_.data() + begin;
		Entry* last = points_.data() + end;
		if (uniform) {
			if (id != 0) std::sort(first, last, [](const Entry& a, const Entry& b) { return a.index < b.index; });
			return id;
		}
		int axis = 0;
		for (int d = 1; d < Dimension; ++d)
			if (Wide(node.upper[axis]) - Wide(node.lower[axis]) < Wide(node.upper[d]) - Wide(node.lower[d])) axis = d;
		T split = std::midpoint(node.lower[axis], node.upper[axis]);
		auto cut = partition_points(first, last, [axis, split](const Entry& p) { return p.point[axis] <= split; });
		int limit = (count - 1) / 4 + 1;
		if (count - leaf_size_ <= leaf_size_) limit = std::max(limit, count - leaf_size_);
		if (cut - first < limit || last - cut < limit) {
			cut = first + count / 2;
			select_nth(first, cut, last, [axis](const Entry& a, const Entry& b) {
				return a.point[axis] == b.point[axis] ? a.index < b.index : a.point[axis] < b.point[axis];
			});
		}
		int middle = int(cut - points_.data());
		construct(begin, middle, index_subtree);
		nodes_[id].right = construct(middle, end, index_subtree);
		return id;
	}
	bool promising(Distance bound, std::uint32_t id, const neighbor_type& best) const {
		return Less{}({nodes_[id].minimum, bound}, best);
	}
	static bool contains(const Node& node, const point_type& query) {
		for (int d = 0; d < Dimension; ++d)
			if (query[d] < node.lower[d] || query[d] > node.upper[d]) return false;
		return true;
	}
	bool covers_ball(const Node& node, const point_type& query, Distance best) const {
		for (int d = 0; d < Dimension; ++d)
			if (nodes_[0].lower[d] != nodes_[0].upper[d] && (square_difference(query[d], node.lower[d]) <= best ||
				square_difference(query[d], node.upper[d]) <= best)) return false;
		return true;
	}
	void nearest_node(std::uint32_t id, const point_type& query, int exclude, neighbor_type& best) const {
		const auto& node = nodes_[id];
		if (!node.right) {
			if (node.end - node.begin > leaf_size_) {
				neighbor_type candidate{points_[node.begin + (node.minimum == exclude)].index, distance(query, node.lower)};
				if (Less{}(candidate, best)) best = candidate;
				return;
			}
			auto local = best;
			for (int i = node.begin; i < node.end; ++i) {
				const auto& point = points_[i];
				if (point.index == exclude) continue;
				auto d = distance(query, point.point);
				local.index = d == local.distance_squared ? std::min(local.index, point.index) :
					(d < local.distance_squared ? point.index : local.index);
				local.distance_squared = std::min(local.distance_squared, d);
			}
			best = local;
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
			if (node.end - node.begin > leaf_size_) {
				auto d = distance(query, node.lower);
				for (int i = node.begin; i < node.end; ++i) {
					int index = points_[i].index;
					if (index == exclude) continue;
					if (!accept({index, d})) break;
					add({index, d});
				}
				return;
			}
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
			for (int d = 0; d < Dimension; ++d) {
				found &= lower[d] <= points_[i].point[d];
				found &= points_[i].point[d] < upper[d];
			}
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
		if (!points.empty()) {
			next.nodes_.reserve(std::min(points.size() * 2, (points.size() / std::size_t(leaf_size) + 1) * 4));
			if (points.size() >= 4 * local_size && leaf_size <= local_size)
				next.local_roots_.resize((points.size() + sample_step - 1) / sample_step);
			next.construct(0, int(points.size()));
			if (next.nodes_[0].right) {
				next.positions_.resize(points.size());
				for (int i = 0; i < int(points.size()); ++i) next.positions_[next.points_[i].index] = i;
			}
		}
		*this = std::move(next);
	}
	int size() const { return int(points_.size()); }
	bool empty() const { return points_.empty(); }
	int leaf_size() const { return leaf_size_; }
	const point_type& point(int index) const {
		assert(0 <= index && index < size());
		return points_[positions_.empty() ? index : positions_[index]].point;
	}
	std::optional<neighbor_type> nearest(const point_type& query, int exclude = -1) const {
		check_point(query);
		check_exclude(exclude);
		if (empty() || (size() == 1 && exclude == 0)) return std::nullopt;
		if (size() <= leaf_size_) {
			int i = exclude == 0 ? 1 : 0;
			neighbor_type first{i, distance(query, points_[i].point)};
			auto scan = [&](int begin, int end) {
				for (int j = begin; j < end; ++j) {
					Distance value = distance(query, points_[j].point);
					first.index = value < first.distance_squared ? j : first.index;
					first.distance_squared = std::min(first.distance_squared, value);
				}
			};
			scan(i + 1, exclude);
			scan(std::max(exclude + 1, i + 1), size());
			return first;
		}
		neighbor_type best{std::numeric_limits<int>::max(), std::numeric_limits<Distance>::max()};
		if (!nodes_[0].right) return neighbor_type{int(exclude == 0), distance(query, nodes_[0].lower)};
		if (exclude >= 0 && !local_roots_.empty()) {
			int pos = positions_[exclude];
			auto id = local_roots_[pos / sample_step];
			if (pos >= nodes_[id].end) id = local_roots_[pos / sample_step + 1];
			if (contains(nodes_[id], query)) {
				nearest_node(id, query, exclude, best);
				if (covers_ball(nodes_[id], query, best.distance_squared)) return best;
			}
		}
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
		if (!nodes_[0].right && nodes_[0].lower == nodes_[0].upper) {
			auto d = distance(query, nodes_[0].lower);
			result.reserve(k);
			for (int i = 0; i < k; ++i) result.push_back({i + (exclude >= 0 && i >= exclude), d});
			return result;
		}
		if (k == available) {
			result.reserve(k);
			for (const auto& point : points_)
				if (point.index != exclude) result.push_back({point.index, distance(query, point.point)});
		} else if (k <= 8) {
			result.reserve(k);
			auto accept = [&](neighbor_type bound) { return int(result.size()) < k || Less{}(bound, result.back()); };
			auto add = [&](neighbor_type candidate) __attribute__((always_inline)) {
				if (int(result.size()) < k) result.push_back(candidate);
				else if (!Less{}(candidate, result.back())) return;
				int i = int(result.size()) - 1;
				while (i && Less{}(candidate, result[i - 1])) {
					result[i] = result[i - 1];
					--i;
				}
				result[i] = candidate;
			};
			nearest_k_node(0, query, exclude, accept, add);
			return result;
		} else if (k <= 32) {
			Heap heap;
			heap.reserve(k);
			auto accept = [&](neighbor_type bound) { return int(heap.size()) < k || Less{}(bound, heap.top()); };
			auto add = [&](neighbor_type candidate) __attribute__((always_inline)) {
				if (int(heap.size()) < k) heap.push(candidate);
				else if (Less{}(candidate, heap.top())) heap.replace_top(candidate);
			};
			nearest_k_node(0, query, exclude, accept, add);
			result = heap.values();
		} else {
			neighbor_type limit{std::numeric_limits<int>::max(), std::numeric_limits<Distance>::max()};
			auto capacity = std::min(std::size_t(available), std::size_t(k) + k / 2);
			result.reserve(capacity);
			auto trim = [&] {
				select_nth(result.data(), result.data() + k - 1, result.data() + result.size(), Less{});
				result.resize(k);
				limit = result.back();
			};
			auto accept = [&](neighbor_type bound) { return Less{}(bound, limit); };
			auto add = [&](neighbor_type candidate) __attribute__((always_inline)) {
				if (!accept(candidate)) return;
				result.push_back(candidate);
				if (int(result.size()) == k) limit = *std::max_element(result.begin(), result.end(), Less{});
				else if (result.size() == capacity) trim();
			};
			nearest_k_node(0, query, exclude, accept, add);
			if (result.size() > std::size_t(k) + k / 8) trim();
		}
		if constexpr (std::numeric_limits<Distance>::is_integer) {
			if (k >= 512) {
				stable_radix_sort<8>(result, [](const neighbor_type& x) { return unsigned(x.index); });
				stable_radix_sort<8>(result, [](const neighbor_type& x) { return std::uint64_t(x.distance_squared); });
				if constexpr (sizeof(Distance) > 8)
					stable_radix_sort<8>(result, [](const neighbor_type& x) { return std::uint64_t(x.distance_squared >> 64); });
				result.resize(k);
				return result;
			}
		}
		std::sort(result.begin(), result.end(), Less{});
		result.resize(k);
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
