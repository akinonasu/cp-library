#ifndef DISTINCT_SUBSTRINGS_HPP
#define DISTINCT_SUBSTRINGS_HPP

#include "../components/sequence_compare.hpp"
#include "../components/suffix_array.hpp"
#include <algorithm>
#include <array>
#include <bit>
#include "../components/assert.hpp"
#include <cstdint>
#include <cstring>
#include <limits>
#include <memory>
#include <span>
#include <string_view>
#include <utility>
#include <vector>

namespace distinct_substrings_detail {
using View = std::string_view;
using Count = std::uint64_t;
using Word = std::uint32_t;

template <class Position>
Count scan(View s, std::span<const int> sa, int *phi, Position pos) {
	const int m = int(sa.size()), n = int(s.size());
	int prev = n;
	for (int i : sa) phi[i] = std::exchange(prev, pos(i));
	Count sum = 0;
	int end = 0;
	for (int i = 0; i < m; ++i) {
		const int p = pos(i), q = phi[i];
		int h = 0;
		if (q != n) {
			h = std::max(0, end - p);
			h += sequence_compare_detail::prefix(s.data() + p + h, s.data() + q + h, n - std::max(p, q) - h);
		}
		end = p + h;
		phi[i] = h;
		sum += h;
	}
	return sum;
}

inline Count by_suffix_array(View s) {
	const auto sa = suffix_array_detail::bytes(s);
	auto phi = std::make_unique_for_overwrite<int[]>(s.size());
	return Count(s.size()) * (s.size() + 1) / 2 - scan(s, sa, phi.get(), [](int i) { return i; });
}

inline Count gaps(View s, char delimiter) {
	constexpr int kinds = 8, width = 16;
	View dict[kinds];
	int k = 0, start = 0, n = int(s.size());
	std::vector<int> points;
	std::vector<unsigned char> labels;
	points.reserve(n / 4);
	labels.reserve(n / 4);
	for (int i = 0; ; ++i) {
		if (i - start > width) return 0;
		if (i < n && s[i] != delimiter) continue;
		const auto part = s.substr(start, i - start);
		int t = 0;
		while (t < k && dict[t] != part) ++t;
		if (t == k) {
			if (k == kinds) return 0;
			dict[k++] = part;
		}
		labels.push_back(t);
		if (i == n) break;
		if (int(points.size()) >= n / 3) return 0;
		points.push_back(i);
		start = i + 1;
	}
	const int m = int(points.size());
	std::vector<View> plain;
	std::array<int, 1 << kinds> weights{};
	for (int i = 0; i < k; ++i) {
		for (std::size_t a = 0; a < dict[i].size(); ++a)
			for (std::size_t b = a + 1; b <= dict[i].size(); ++b)
				plain.push_back(dict[i].substr(a, b - a));
		for (std::size_t a = 0; a <= dict[i].size(); ++a) {
			auto left = dict[i].substr(a);
			int mask = 0;
			for (int j = 0; j < k; ++j) if (dict[j].ends_with(left)) mask |= 1 << j;
			if (std::countr_zero(unsigned(mask)) == i) ++weights[mask];
		}
	}
	std::sort(plain.begin(), plain.end());
	Count result = std::unique(plain.begin(), plain.end()) - plain.begin();
	unsigned char rank[kinds];
	for (int i = 0; i < k; ++i) {
		rank[i] = 1;
		for (int j = 0; j < k; ++j) rank[i] += dict[j] < dict[i];
	}
	std::vector<unsigned char> text(m + 1);
	for (int i = 0; i < m; ++i) text[i] = rank[labels[i + 1]];
	const auto order = suffix_array_detail::encoded_sort(text, m, k + 1);
	const auto sa = std::span(order).subspan(1);
	auto lcp = std::make_unique_for_overwrite<int[]>(m);
	scan(s, sa, lcp.get(), [&](int i) { return points[i]; });
	for (int mask = 1; mask < (1 << k); ++mask) if (weights[mask]) {
		int common = 0;
		Count count = 0;
		for (int i : sa) {
			common = std::min(common, lcp[i]);
			if (mask >> labels[i] & 1) {
				count += n - points[i] - common;
				common = n;
			}
		}
		result += count * weights[mask];
	}
	return result;
}

template <bool Split>
Count buckets(View s, const unsigned *code, unsigned sigma, int k, unsigned scale) {
	const int n = int(s.size());
	const auto *p = reinterpret_cast<const unsigned char *>(s.data());
	const unsigned words = scale * sigma;
	const unsigned extra = Split ? std::bit_width(unsigned(n) / words) - 1 : 0;
	const unsigned groups = 1u << extra, bits = std::bit_width(unsigned(n));
	const Word mask = (1u << bits) - 1;
	Word tag[256];
	for (unsigned c = 0; c < sigma; ++c) tag[c] = 1u << (bits + (c >> extra) % (32 - bits));

	std::vector<Word> heads(words * groups);
	auto links = std::make_unique_for_overwrite<Word[]>(n - k);
	std::vector<unsigned char> seen(Split ? words : scale);
	unsigned key = 0;
	for (int i = 0; i < k - 1; ++i) key = key * sigma + code[p[i]];
	int fresh = 0;
	for (int i = 0; i < n - k; ++i) {
		if constexpr (!Split) seen[key] = 1;
		key = key * sigma + code[p[i + k - 1]];
		if constexpr (Split) seen[key] = 1;
		const unsigned next = code[p[i + k]];
		Word &row = heads[(key << extra) | (next & (groups - 1))];
		if constexpr (!Split) fresh += row == 0;
		const Word bit = tag[next];
		links[i] = row & (mask | bit);
		row = (row & ~mask) | bit | unsigned(i + 1);
		key -= code[p[i]] * scale;
	}

	if constexpr (!Split) seen[key] = 1;
	key = key * sigma + code[p[n - 1]];
	if constexpr (Split) scale = words;
	else {
		fresh += heads[key] == 0;
		key -= code[p[n - k]] * scale;
	}
	Count result = Count(n - k) * (n - k + 1) / 2 + fresh;
	for (int length = Split ? k : k - 1; length; --length) {
		seen[key] = 1;
		scale /= sigma;
		key -= code[p[n - length]] * scale;
		for (unsigned i = 0; i < scale; ++i) {
			unsigned used = 0;
			for (unsigned j = 0; j < sigma; ++j) used += seen[i * sigma + j];
			result += used;
			seen[i] = used != 0;
		}
	}

	int budget = 4 * n;
	for (int i = 0; i < n - k; ++i) if (links[i] > mask) {
		int best = 0;
		for (int j = int(links[i] & mask) - 1; j >= 0; j = int(links[j] & mask) - 1) {
			int h = sequence_compare_detail::prefix(p + i + k, p + j + k, n - i - k);
			if ((budget -= 1 + h) < 0) return 0;
			best = std::max(best, h);
		}
		result -= best;
	}
	return result;
}

inline Count by_prefix(View s) {
	unsigned code[256]{}, sigma = 0;
	for (unsigned char c : s) code[c] = 1;
	for (auto &x : code) if (x) x = sigma++;
	unsigned scale = 1;
	int k = 1;
	while (scale * sigma <= 2 * s.size() / sigma) scale *= sigma, ++k;
	if (scale * sigma <= s.size() / 2) return buckets<true>(s, code, sigma, k, scale);
	return buckets<false>(s, code, sigma, k, scale);
}
}

[[nodiscard]] inline std::uint64_t distinct_substrings(std::string_view s) {
	using namespace distinct_substrings_detail;
	assert(s.size() < std::size_t(std::numeric_limits<int>::max()));
	const int n = int(s.size());
	if (n <= 1 || !std::memcmp(s.data(), s.data() + 1, n - 1)) return n;
	if (n >= 4096) {
		auto period = s.substr(0, n / 16 + 64).find(s.substr(0, 64), 1);
		if (period != std::string_view::npos && s.substr(period) == s.substr(0, n - period)) {
			const auto prefix = 2 * period - 1;
			return by_suffix_array(s.substr(0, prefix)) + std::uint64_t(n - prefix) * period;
		}

		int freq[256]{};
		for (int i = 0; i < 512; ++i) ++freq[static_cast<unsigned char>(s[i])];
		int d = -1;
		for (int i = 0; i < 256; ++i)
			if (freq[i] >= 32 && freq[i] <= 180 && (d < 0 || freq[i] < freq[d])) d = i;
		if (d >= 0) {
			if (auto result = gaps(s, char(d))) return result;
		}
		if (n < (1 << 24) && *std::max_element(freq, freq + 256) < 448) {
			if (auto result = by_prefix(s)) return result;
		}
	}
	return by_suffix_array(s);
}

#endif
