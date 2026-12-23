#ifndef INVERSION_COUNT_HPP
#define INVERSION_COUNT_HPP

#include "../components/inversion_merge.hpp"
#include "../components/radix_sort.hpp"
#include "../components/assert.hpp"
#include <concepts>
#include <cstddef>
#include <cstdint>
#include <functional>
#include <limits>
#pragma push_macro("all")
#undef all
#include <ranges>
#pragma pop_macro("all")
#include <type_traits>
#include <vector>

template<class Range, class Compare = std::less<>>
	requires std::ranges::random_access_range<const Range> && std::ranges::sized_range<const Range> &&
		requires(Compare &compare, std::ranges::iterator_t<const Range> first) {
			bool(compare(first[0], first[0]));
		}
std::int64_t inversion_count(const Range &a, Compare compare = {}) {
	assert(std::ranges::size(a) <= std::size_t(std::numeric_limits<int>::max()));
	const std::size_t n = std::ranges::size(a);
	auto first = std::ranges::begin(a);
	std::int64_t equal_pairs = 0;
	auto [prefix, reversed] = inversion_detail::scan_monotone(n,
		[&](std::size_t i, std::size_t j) { return bool(compare(first[i], first[j])); },
		[&](std::size_t, std::size_t previous) { equal_pairs += static_cast<std::int64_t>(previous); });
	if (prefix >= n) return 0;
	if (reversed) return static_cast<std::int64_t>(n) * (n - 1) / 2 - equal_pairs;
	using T = std::ranges::range_value_t<const Range>;
	constexpr bool cached = std::is_trivially_copyable_v<T> && sizeof(T) <= 16 &&
		std::is_default_constructible_v<T> && std::is_copy_constructible_v<T> &&
		std::is_copy_assignable_v<T> && !std::is_same_v<T, bool>;
	using Stored = std::conditional_t<cached, T, int>;
	std::vector<Stored> current(n), buffer(n);
	for (std::size_t i = 0; i < n; ++i) {
		if constexpr (cached) current[i] = first[i];
		else current[i] = static_cast<int>(i);
	}
	auto value = [&](const Stored &x) -> decltype(auto) {
		if constexpr (cached) return (x);
		else return first[x];
	};
	constexpr bool cheap_compare = std::is_arithmetic_v<T> &&
		(std::is_same_v<Compare, std::less<>> || std::is_same_v<Compare, std::greater<>>);
	return inversion_detail::merge_sort<true, cheap_compare>(current, buffer, prefix,
		[&](const Stored &x, const Stored &y) { return bool(compare(value(x), value(y))); });
}

template<class A, class B>
	requires std::ranges::random_access_range<const A> && std::ranges::sized_range<const A> &&
		std::ranges::random_access_range<const B> && std::ranges::sized_range<const B> &&
		std::same_as<std::ranges::range_value_t<const A>, std::ranges::range_value_t<const B>> &&
		std::integral<std::ranges::range_value_t<const A>> && (sizeof(std::ranges::range_value_t<const A>) <= 8)
std::int64_t inversion_count(const A &a, const B &b) {
	if (std::ranges::size(a) != std::ranges::size(b)) return -1;
	assert(std::ranges::size(a) <= std::size_t(std::numeric_limits<int>::max()));
	if (std::ranges::equal(a, b)) return 0;
	using T = std::ranges::range_value_t<const A>;
	using U = std::make_unsigned_t<std::conditional_t<std::is_same_v<T, bool>, unsigned char, T>>;
	const int n = static_cast<int>(std::ranges::size(a));
	auto sorted_positions = [](auto first, int n) {
		std::vector<std::pair<U, int>> positions(n);
		for (int i = 0; i < n; ++i) positions[i] = {U(first[i]), i};
		stable_radix_sort<11>(positions, [](const auto &p) { return p.first; });
		return positions;
	};
	auto x = sorted_positions(std::ranges::begin(a), n), y = sorted_positions(std::ranges::begin(b), n);
	std::vector<int> permutation(n);
	for (int i = 0; i < n; ++i) {
		if (x[i].first != y[i].first) return -1;
		permutation[x[i].second] = y[i].second;
	}
	return inversion_count(permutation);
}

#endif
