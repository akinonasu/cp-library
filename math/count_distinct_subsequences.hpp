#ifndef CP_MATH_COUNT_DISTINCT_SUBSEQUENCES_HPP
#define CP_MATH_COUNT_DISTINCT_SUBSEQUENCES_HPP

#include "mint.hpp"
#include "../components/radix_sort.hpp"
#include <algorithm>
#include "../components/assert.hpp"
#include <climits>
#include <cstddef>
#include <cstdint>
#include <numeric>
#include <type_traits>
#include <vector>

namespace distinct_subsequences_detail {
template<class T, class Index>
T count(std::size_t n, int alphabet_size, Index index) {
	std::vector<T> previous(alphabet_size, T(0));
	T total = 1;
	for (std::size_t i = 0; i < n; ++i) {
		const int x = index(i);
		assert(0 <= x && x < alphabet_size);
		const T extra = total - previous[x];
		previous[x] = total;
		total += extra;
	}
	return total - T(1);
}
}

template<class T = mint>
[[nodiscard]] T count_distinct_subsequences(const std::vector<int> &a, int alphabet_size) {
	assert(alphabet_size >= 0);
	return distinct_subsequences_detail::count<T>(a.size(), alphabet_size, [&](std::size_t i) { return a[i]; });
}

template<class T = mint, class Value>
[[nodiscard]] T count_distinct_subsequences(const std::vector<Value> &a) {
	if (a.empty()) return T(0);
	constexpr bool integer = std::is_integral_v<Value> && sizeof(Value) <= 8;
	if constexpr (integer) {
		Value lo = a[0], hi = a[0];
		for (Value x : a) lo = std::min(lo, x), hi = std::max(hi, x);
		const auto width = std::uint64_t(hi) - std::uint64_t(lo);
		if (width < std::uint64_t(INT_MAX) && (width <= a.size() || (sizeof(T) <= 4 && width / 2 < a.size())))
			return distinct_subsequences_detail::count<T>(a.size(), int(width + 1), [&](std::size_t i) {
				return int(std::uint64_t(a[i]) - std::uint64_t(lo));
			});
	}
	std::vector<int> ids(a.size());
	if constexpr (integer) {
		int distinct = 0;
		if (a.size() <= UINT32_MAX && a.size() <= std::vector<std::uint32_t>().max_size() / 2) {
			const auto slots = 2 * a.size() - a.size() / 4;
			std::vector<std::uint32_t> first(slots);
			std::size_t budget = 2 * a.size();
			for (std::size_t i = 0; i < a.size(); ++i) {
				const std::uint64_t hash = std::uint64_t(a[i]) * 0x9e3779b97f4a7c15ULL;
				std::size_t h = (__uint128_t(hash) * slots) >> 64;
				while (first[h] && a[first[h] - 1] != a[i] && budget) {
					if (++h == slots) h = 0;
					--budget;
				}
				if (!budget) {
					distinct = 0;
					break;
				}
				if (first[h]) ids[i] = ids[first[h] - 1];
				else first[h] = std::uint32_t(i + 1), ids[i] = distinct++;
			}
		}
		if (distinct) return count_distinct_subsequences<T>(ids, distinct);
	}
	auto compress = [&]<class Index>() {
		std::vector<Index> order(a.size());
		std::iota(order.begin(), order.end(), Index(0));
		radix_sort_detail::sort_by_key<11>(order, [&](Index i) -> decltype(auto) { return a[i]; });
		int id = 0;
		auto prev = order[0];
		for (auto i : order) {
			id += !(a[prev] == a[i]);
			ids[i] = id;
			prev = i;
		}
		return id + 1;
	};
	const int size = a.size() <= UINT32_MAX ? compress.template operator()<std::uint32_t>() : compress.template operator()<std::size_t>();
	return count_distinct_subsequences<T>(ids, size);
}

#endif
