#ifndef STATIC_RANGE_INVERSIONS_HPP
#define STATIC_RANGE_INVERSIONS_HPP

#include "../sequence/inversion_count.hpp"
#include "../components/incremental_prefix_count.hpp"
#include "../components/radix_sort.hpp"
#include "mo_order.hpp"
#include <algorithm>
#include "../components/assert.hpp"
#include <cstddef>
#include <cstdint>
#include <functional>
#include <limits>
#include <numeric>
#pragma push_macro("all")
#undef all
#include <ranges>
#pragma pop_macro("all")
#include <type_traits>
#include <utility>
#include <vector>

template<class Range, class Compare = std::less<>>
	requires std::ranges::random_access_range<const Range> && std::ranges::sized_range<const Range>
std::vector<std::int64_t> static_range_inversion_counts(const Range &values,
	const std::vector<std::pair<int, int>> &ranges, Compare compare = {}) {
	assert(std::ranges::size(values) <= std::size_t(std::numeric_limits<int>::max()));
	assert(ranges.size() <= std::size_t(std::numeric_limits<int>::max()));
	const int n = int(std::ranges::size(values)), q = int(ranges.size());
	for ([[maybe_unused]] auto [l, r] : ranges) assert(0 <= l && l <= r && r <= n);
	std::vector<std::int64_t> answer(q);
	if (!q || n < 2) return answer;
	auto first = std::ranges::begin(values);
	std::int64_t total_length = 0;
	for (auto [l, r] : ranges) {
		total_length += r - l;
		if (total_length > n) break;
	}
	if (total_length <= n) {
		for (int i = 0; i < q; ++i) {
			auto [l, r] = ranges[i];
			answer[i] = inversion_count(std::ranges::subrange(first + l, first + r), compare);
		}
		return answer;
	}
	using T = std::ranges::range_value_t<const Range>;
	std::vector<int> ordered(n), rank(n);
	if constexpr (std::is_integral_v<T> && !std::is_same_v<T, bool> && sizeof(T) <= 8 &&
		(std::is_same_v<Compare, std::less<>> || std::is_same_v<Compare, std::greater<>>)) {
		using U = std::make_unsigned_t<T>;
		std::iota(ordered.begin(), ordered.end(), 0);
		stable_radix_sort(ordered, [&](int i) {
			U key = U(first[i]);
			if constexpr (std::is_signed_v<T>) key ^= U(1) << (std::numeric_limits<U>::digits - 1);
			if constexpr (std::is_same_v<Compare, std::greater<>>) key = U(~key);
			return key;
		});
	} else {
		auto less = [&](int i, int j) { return bool(compare(first[i], first[j])); };
		auto &equal_before = rank;
		auto [prefix, reversed] = inversion_detail::scan_monotone(n, less, [&](std::size_t i, std::size_t previous) {
			equal_before[i] = static_cast<int>(previous);
		});
		if (prefix == std::size_t(n)) return answer;
		if (reversed) {
			auto &group_end = ordered;
			for (int i = n, end = n; i-- > 0;) {
				group_end[i] = end;
				if (!equal_before[i]) end = i;
			}
			std::vector<std::int64_t> equal_pairs(std::size_t(n) + 1);
			for (int i = 0; i < n; ++i) equal_pairs[i + 1] = equal_pairs[i] + equal_before[i];
			for (int i = 0; i < q; ++i) {
				auto [l, r] = ranges[i];
				if (r - l < 2) continue;
				const auto crossing = std::int64_t(equal_before[l]) * (std::min(r, group_end[l]) - l);
				answer[i] = std::int64_t(r - l) * (r - l - 1) / 2 - (equal_pairs[r] - equal_pairs[l] - crossing);
			}
			return answer;
		}
		std::iota(ordered.begin(), ordered.end(), 0);
		if constexpr (std::is_trivially_copyable_v<T>) {
			inversion_detail::merge_sort<false, false>(ordered, rank, prefix, less);
		} else {
			std::sort(ordered.begin(), ordered.end(), [&](int i, int j) {
				return i < j ? !less(j, i) : less(i, j);
			});
		}
	}
	for (int i = 0; i < n; ++i) rank[ordered[i]] = i;
	auto queries = mo_order(ranges);
	struct Event {
		std::uint32_t next;
		int left, right, query, kind;
	};
	constexpr auto none = std::numeric_limits<std::uint32_t>::max();
	std::vector<std::uint32_t> heads(n, none);
	std::vector<Event> events;
	events.reserve(std::size_t(q) * 2);
	auto add = [&](int sweep, int l, int r, int sign, bool length, int query) {
		if (sweep >= 0) {
			events.push_back({heads[sweep], l, r, query, sign * (1 + int(length))});
			heads[sweep] = std::uint32_t(events.size() - 1);
		}
	};
	int left = 0, right = 0;
	for (int i : queries) {
		auto [l, r] = ranges[i];
		if (right < r) add(left - 1, right, r, 1, false, i), right = r;
		if (l < left) add(right - 1, l, left, 1, true, i), left = l;
		if (r < right) add(left - 1, r, right, -1, false, i), right = r;
		if (left < l) add(right - 1, left, l, -1, true, i), left = l;
	}
	std::vector<std::int64_t> prefix(std::size_t(n) + 1), delta(q);
	auto sweep_events = [&](auto count, auto increment) {
		for (int sweep = 0; sweep < n; ++sweep) {
			const int key = rank[sweep];
			prefix[sweep + 1] = prefix[sweep] + count(key);
			increment(key);
			for (std::size_t i = heads[sweep]; i != none; i = events[i].next) {
				const auto &event = events[i];
				std::int64_t sum = 0;
				if (event.kind == 2 || event.kind == -2)
					sum = (2 * std::int64_t(sweep) + 3 - event.left - event.right) * (event.right - event.left) / 2;
				for (int p = event.left; p < event.right; ++p) sum -= count(rank[p]);
				delta[event.query] += event.kind > 0 ? sum : -sum;
			}
		}
	};
	auto process = [&]<bool ThreeLevels>() {
		int shift = 0;
		if constexpr (ThreeLevels) {
			while ((std::uint64_t(1) << (3 * shift)) < std::uint64_t(n)) ++shift;
		} else {
			while ((std::uint64_t(1) << (2 * shift + 2)) <= std::uint64_t(n)) ++shift;
		}
		std::vector<std::uint16_t> direct(n);
		std::vector<int> middle(((n - 1) >> shift) + 1);
		std::vector<int> top(ThreeLevels ? ((n - 1) >> (2 * shift)) + 1 : 0);
		auto count = [&](int key) {
			int value = direct[key] + middle[key >> shift];
			if constexpr (ThreeLevels) value += top[key >> (2 * shift)];
			return value;
		};
		auto increment = [&](int key) {
			const int group = key >> shift;
			int middle_begin = 0;
			if constexpr (ThreeLevels) {
				const int outer = group >> shift;
				for (int i = 0; i < outer; ++i) ++top[i];
				middle_begin = outer << shift;
			}
			for (int i = middle_begin; i < group; ++i) ++middle[i];
			for (int i = group << shift; i <= key; ++i) ++direct[i];
		};
		sweep_events(count, increment);
	};
	if (n <= (1 << 20) || std::int64_t(q) * 8 >= n) process.template operator()<false>();
	else if (std::int64_t(q) * q <= n) {
		IncrementalPrefixCount counts(n);
		sweep_events([&](int key) { return counts.prefix(n - key); }, [&](int key) { counts.increment(n - 1 - key); });
	} else process.template operator()<true>();
	std::int64_t sum = 0;
	for (int i : queries) {
		sum += delta[i];
		auto [l, r] = ranges[i];
		answer[i] = sum + prefix[r] - prefix[l];
	}
	return answer;
}

#endif
