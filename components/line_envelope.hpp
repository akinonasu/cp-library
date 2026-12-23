#ifndef LINE_ENVELOPE_HPP
#define LINE_ENVELOPE_HPP

#include "radix_sort.hpp"
#include <algorithm>
#include "assert.hpp"
#include <cstddef>
#include <cstdint>
#include <utility>
#include <vector>

namespace li_chao_detail {
inline std::vector<std::int64_t> initial_minima(std::vector<std::pair<std::int32_t, std::int64_t>> lines,
											  const std::vector<std::int64_t> &xs) {
	if (xs.empty()) return {};
	assert(!lines.empty() && std::is_sorted(xs.begin(), xs.end()));
	auto left = lines.front(), right = left;
	auto eval = [](const auto &f, std::int64_t x) { return f.first * x + f.second; };
	for (const auto &f : lines) {
		if (eval(f, xs.front()) < eval(left, xs.front())) left = f;
		if (eval(f, xs.back()) < eval(right, xs.back())) right = f;
	}
	if (left == right) lines = {left};
	else {
		const std::int64_t da = std::int64_t(left.first) - right.first;
		const __int128_t db = __int128_t(right.second) - left.second;
		std::erase_if(lines, [&](const auto &f) {
			return (__int128_t(f.second) - left.second) * da > (std::int64_t(left.first) - f.first) * db;
		});
	}
	radix_sort_detail::sort_by_key<11>(lines, [](const auto &f) { return f.first; });
	std::size_t used = 0;
	for (auto [a, b] : lines) {
		if (used && lines[used - 1].first == a) {
			if (lines[used - 1].second <= b) continue;
			--used;
		}
		while (used >= 2) {
			auto [x, y] = lines[used - 2];
			auto [u, v] = lines[used - 1];
			if ((__int128_t(v) - y) * (std::int64_t(a) - u) < (__int128_t(b) - v) * (std::int64_t(u) - x)) break;
			--used;
		}
		lines[used++] = {a, b};
	}
	std::vector<std::int64_t> result;
	result.reserve(xs.size());
	for (auto x : xs) {
		while (used > 1 && eval(lines[used - 2], x) <= eval(lines[used - 1], x)) --used;
		result.push_back(eval(lines[used - 1], x));
	}
	return result;
}
}

#endif
