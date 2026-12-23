#ifndef PACKED_CONVEX_HULL_HPP
#define PACKED_CONVEX_HULL_HPP

#include "radix_sort.hpp"
#include <algorithm>
#include "assert.hpp"
#include <cstdint>
#include <limits>
#include <optional>
#include <type_traits>
#include <utility>
#include <vector>

namespace packed_convex_hull_detail {
struct Entry {
	std::uint64_t key;
	int index;
};
inline std::int64_t cross(std::uint64_t a, std::uint64_t b, std::uint64_t c) {
	std::int64_t x = a >> 32, y = std::uint32_t(a);
	return (std::int64_t(b >> 32) - x) * (std::int64_t(std::uint32_t(c)) - y)
		- (std::int64_t(std::uint32_t(b)) - y) * (std::int64_t(c >> 32) - x);
}
inline std::uint64_t key(std::uint64_t value) { return value; }
inline std::uint64_t key(Entry value) { return value.key; }
template <class Value>
std::vector<Value> build(std::vector<Value> order, bool keep_collinear) {
	if (order.size() < 256) std::sort(order.begin(), order.end(), [](const Value &a, const Value &b) { return key(a) < key(b); });
	else stable_radix_sort<11>(order, [](const Value &value) { return key(value); });
	order.erase(std::unique(order.begin(), order.end(), [](const Value &a, const Value &b) { return key(a) == key(b); }), order.end());
	if (order.size() <= 2 || (keep_collinear && std::all_of(order.begin() + 2, order.end(), [&](const Value &value) {
		return !cross(key(order[0]), key(order[1]), key(value));
	}))) {
		return order;
	}
	std::vector<Value> hull;
	hull.reserve(order.size() * 2);
	auto append = [&](Value value, std::size_t base) {
		while (hull.size() >= base) {
			auto turn = cross(key(hull[hull.size() - 2]), key(hull.back()), key(value));
			if (turn > 0 || (keep_collinear && !turn)) break;
			hull.pop_back();
		}
		hull.push_back(value);
	};
	for (auto value : order) append(value, 2);
	std::size_t base = hull.size() + 1;
	for (std::size_t i = order.size() - 1; i-- > 0;) append(order[i], base);
	hull.pop_back();
	return hull;
}
inline std::uint64_t distance_squared(std::uint64_t p, std::uint64_t q) {
	std::int64_t x = std::int64_t(p >> 32) - std::int64_t(q >> 32);
	std::int64_t y = std::int64_t(std::uint32_t(p)) - std::uint32_t(q);
	return std::uint64_t(x * x + y * y);
}
template <class Pair, class P, class Greater>
std::optional<Pair> diameter(const std::vector<P> &polygon, Greater greater) {
	using Index = decltype(Pair::first);
	assert(polygon.size() <= std::size_t(std::numeric_limits<Index>::max()));
	Index n = Index(polygon.size());
	if (!n) return std::nullopt;
	if (n == 1) return Pair{0, 0, 0};
	Pair result{0, 1, distance_squared(polygon[0], polygon[1])};
	auto update = [&](Index a, Index b) {
		auto d = distance_squared(polygon[a], polygon[b]);
		if (d > result.squared_distance) result = {a, b, d};
	};
	for (Index i = 0, j = 1; i < n; ++i) {
		Index next = i + 1 == n ? 0 : i + 1;
		auto area = cross(polygon[i], polygon[next], polygon[j]);
		for (;;) {
			Index after = j + 1 == n ? 0 : j + 1;
			auto candidate = cross(polygon[i], polygon[next], polygon[after]);
			if constexpr (std::is_floating_point_v<decltype(area)>) {
				if (!greater(candidate, area) && !greater(area, candidate)) {
					Index other = candidate > area ? j : after;
					update(i, other);
					update(next, other);
				}
				if (candidate <= area) break;
			} else if (!greater(candidate, area)) break;
			area = std::move(candidate);
			j = after;
		}
		update(i, j);
		update(next, j);
	}
	return result;
}
inline std::pair<std::uint64_t, std::uint64_t> diameter(const std::vector<std::uint64_t> &hull) {
	struct Pair { std::size_t first, second; std::uint64_t squared_distance; };
	auto result = diameter<Pair>(hull, [](std::int64_t a, std::int64_t b) { return a > b; });
	return {hull[result->first], hull[result->second]};
}

}

#endif
