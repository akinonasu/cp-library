#line 1 "test/mo_inversions.test.cpp"
#define PROBLEM "https://judge.yosupo.jp/problem/static_range_inversions_query"
#line 1 "data_structure/static_range_inversions.hpp"



#line 1 "sequence/inversion_count.hpp"



#line 1 "components/inversion_merge.hpp"



#include <algorithm>
#include <cstddef>
#include <cstdint>
#include <utility>
#include <vector>

namespace inversion_detail {
template<class Less, class Equal>
std::pair<std::size_t, bool> scan_monotone(std::size_t n, Less less, Equal equal) {
	if (n == 0) return {0, false};
	std::size_t prefix = 1;
	while (prefix < n && !less(prefix, prefix - 1)) ++prefix;
	if (prefix == n || (prefix > 1 && less(0, prefix - 1))) return {prefix, false};
	for (std::size_t i = 1; i < prefix; ++i) equal(i, i);
	std::size_t start = prefix;
	for (std::size_t i = prefix + 1; i < n; ++i) {
		if (less(i, i - 1)) start = i;
		else if (less(i - 1, i)) return {prefix, false};
		else equal(i, i - start);
	}
	return {prefix, true};
}

template<bool Count, bool CheapCompare, class T, class Less>
std::int64_t merge_sort(std::vector<T> &current, std::vector<T> &buffer, std::size_t prefix, Less less) {
	const auto n = current.size();
	std::int64_t result = 0;
	constexpr std::size_t block = 8;
	for (std::size_t l = prefix / block * block; l < n; l += block) {
		const auto end = std::min(l + block, n);
		for (std::size_t i = std::max(l + 1, prefix); i < end; ++i) {
			T x = current[i];
			std::size_t j = i;
			if constexpr (CheapCompare) {
				while (j > l && less(x, current[j - 1])) current[j] = current[j - 1], --j;
			} else if (i == prefix || less(x, current[i - 1])) {
				j = std::upper_bound(current.begin() + l, current.begin() + i - 1, x, less) - current.begin();
				for (std::size_t k = i; k > j; --k) current[k] = current[k - 1];
			}
			current[j] = x;
			if constexpr (Count) result += static_cast<std::int64_t>(i - j);
		}
	}
	for (std::size_t width = block; width < n; width *= 2) {
		for (std::size_t l = 0; l < n; l += 2 * width) {
			const auto mid = std::min(l + width, n), r = std::min(l + 2 * width, n);
			if (mid == r || r <= prefix || !less(current[mid], current[mid - 1])) {
				std::copy(current.begin() + l, current.begin() + r, buffer.begin() + l);
				continue;
			}
			if ((CheapCompare || width >= 32) && less(current[r - 1], current[l])) {
				if constexpr (Count) result += static_cast<std::int64_t>(mid - l) * (r - mid);
				std::copy(current.begin() + mid, current.begin() + r, buffer.begin() + l);
				std::copy(current.begin() + l, current.begin() + mid, buffer.begin() + (l + r - mid));
				continue;
			}
			std::size_t i = l, j = mid, k = l;
			while (i < mid && j < r) {
				if (less(current[j], current[i])) {
					buffer[k++] = current[j++];
					if constexpr (Count) result += static_cast<std::int64_t>(mid - i);
				} else buffer[k++] = current[i++];
			}
			std::copy(current.begin() + i, current.begin() + mid, buffer.begin() + k);
			std::copy(current.begin() + j, current.begin() + r, buffer.begin() + (k + mid - i));
		}
		current.swap(buffer);
	}
	return result;
}
}


#line 1 "components/radix_sort.hpp"



#line 5 "components/radix_sort.hpp"
#include <array>
#line 8 "components/radix_sort.hpp"
#include <type_traits>
#line 11 "components/radix_sort.hpp"

template <int Bits, class T, class Key>
void stable_radix_sort(std::vector<T> &values, Key &&key) {
	static_assert(1 <= Bits && Bits <= 16);
	constexpr unsigned buckets = 1U << Bits, mask = buckets - 1;
	using K = std::remove_cvref_t<decltype(key(std::declval<const T &>()))>;
	static_assert(std::is_integral_v<K> && std::is_unsigned_v<K> && sizeof(K) <= sizeof(std::uint64_t));
	if (values.size() < 2) return;
	if (values.size() < 256) {
		std::stable_sort(values.begin(), values.end(), [&](const T &a, const T &b) { return key(a) < key(b); });
		return;
	}
	std::uint64_t first = key(values.front()), previous = first, varying = 0;
	bool sorted = true;
	for (std::size_t i = 1; i < values.size(); ++i) {
		std::uint64_t current = key(values[i]);
		varying |= first ^ current;
		sorted &= previous <= current;
		previous = current;
	}
	if (sorted) return;
	std::vector<T> scratch(values.size());
	if constexpr (Bits == 11 && sizeof(K) <= 4) {
		if (values.size() <= UINT32_MAX && (varying & mask) && ((varying >> 11) & mask) && (varying >> 22)) {
			std::array<std::array<std::uint32_t, buckets>, 3> counts{};
			for (const auto &value : values) {
				std::uint32_t k = key(value);
				++counts[0][k & mask];
				++counts[1][(k >> 11) & mask];
				++counts[2][k >> 22];
			}
			for (int pass = 0; pass < 3; ++pass) {
				auto &count = counts[pass];
				std::uint32_t sum = 0;
				for (auto &x : count) {
					auto n = x;
					x = sum, sum += n;
				}
				for (auto &&value : values) scratch[count[(std::uint32_t(key(value)) >> (11 * pass)) & mask]++] = std::move(value);
				values.swap(scratch);
			}
			return;
		}
	}
	using Counts = std::conditional_t<(Bits <= 11), std::array<std::size_t, buckets>, std::vector<std::size_t>>;
	Counts count = [] {
		if constexpr (Bits <= 11) return Counts{};
		else return Counts(buckets);
	}();
	for (int shift = 0; shift < 64; shift += Bits) {
		if (!((varying >> shift) & mask)) continue;
		std::fill(count.begin(), count.end(), 0);
		for (const auto &value : values) ++count[(static_cast<std::uint64_t>(key(value)) >> shift) & mask];
		std::size_t sum = 0;
		for (auto &x : count) {
			auto n = x;
			x = sum, sum += n;
		}
		for (auto &&value : values) scratch[count[(static_cast<std::uint64_t>(key(value)) >> shift) & mask]++] = std::move(value);
		values.swap(scratch);
	}
}

template <class T, class Key>
void stable_radix_sort(std::vector<T> &values, Key key) {
	stable_radix_sort<8>(values, std::move(key));
}

namespace radix_sort_detail {
template <int Bits = 8, class T, class Key>
void sort_by_key(std::vector<T> &values, Key key) {
	using K = std::remove_cvref_t<decltype(key(std::declval<const T &>()))>;
	if constexpr (std::is_integral_v<K> && !std::is_same_v<K, bool> && sizeof(K) <= 8 && std::is_default_constructible_v<T>) {
		using U = std::make_unsigned_t<K>;
		constexpr U sign = std::is_signed_v<K> ? U(1) << (sizeof(K) * 8 - 1) : U(0);
		stable_radix_sort<Bits>(values, [&](const T &value) { return U(U(key(value)) ^ sign); });
	} else std::sort(values.begin(), values.end(), [&](const T &a, const T &b) { return key(a) < key(b); });
}
}


#line 1 "components/assert.hpp"



#include <cassert>
#ifndef assert
// oj-bundle may omit a repeated <cassert>.
#include <assert.h>
#endif


#line 7 "sequence/inversion_count.hpp"
#include <concepts>
#line 10 "sequence/inversion_count.hpp"
#include <functional>
#include <limits>
#pragma push_macro("all")
#undef all
#include <ranges>
#pragma pop_macro("all")
#line 18 "sequence/inversion_count.hpp"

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


#line 1 "components/incremental_prefix_count.hpp"



#line 10 "components/incremental_prefix_count.hpp"
#if defined(__x86_64__) || defined(__i386__)
#include <immintrin.h>
#endif

class IncrementalPrefixCount {
	std::vector<std::vector<std::array<std::uint32_t, 16>>> levels;
	int n = 0, total = 0;
	[[maybe_unused]] bool vectorized = false;
	static void add_scalar(std::uint32_t *values, int first) {
		for (int i = first; i < 16; ++i) ++values[i];
	}
#if defined(__x86_64__) || defined(__i386__)
	__attribute__((target("avx2"), always_inline)) static void add_avx2(std::uint32_t *values, int first) {
		if (first == 16) return;
		int i = first & ~7;
		auto active = _mm256_cmpgt_epi32(_mm256_setr_epi32(i, i + 1, i + 2, i + 3, i + 4, i + 5, i + 6, i + 7), _mm256_set1_epi32(first - 1));
		auto p = reinterpret_cast<__m256i *>(values + i);
		_mm256_storeu_si256(p, _mm256_sub_epi32(_mm256_loadu_si256(p), active));
		if (!i) {
			p = reinterpret_cast<__m256i *>(values + 8);
			_mm256_storeu_si256(p, _mm256_add_epi32(_mm256_loadu_si256(p), _mm256_set1_epi32(1)));
		}
	}
	__attribute__((target("avx2"))) void increment_avx2(std::size_t p) {
		add_avx2(levels[0][p >> 4].data(), p & 15);
		for (unsigned level = 1; level < levels.size(); ++level)
			add_avx2(levels[level][p >> (4 * (level + 1))].data(), ((p >> (4 * level)) & 15) + 1);
	}
#endif
  public:
	explicit IncrementalPrefixCount(int size = 0) : n(size) {
		assert(size >= 0);
		for (std::size_t width = std::size_t(size); width > 1 || levels.empty();) {
			width = (width + 15) >> 4;
			levels.emplace_back(width);
		}
#if defined(__x86_64__) || defined(__i386__)
		vectorized = __builtin_cpu_supports("avx2");
#endif
	}
	int size() const { return n; }
	void increment(int p) {
		assert(0 <= p && p < n && total < std::numeric_limits<int>::max());
		++total;
#if defined(__x86_64__) || defined(__i386__)
		if (vectorized) { increment_avx2(unsigned(p)); return; }
#endif
		std::size_t index = unsigned(p);
		add_scalar(levels[0][index >> 4].data(), index & 15);
		for (unsigned level = 1; level < levels.size(); ++level)
			add_scalar(levels[level][index >> (4 * (level + 1))].data(), ((index >> (4 * level)) & 15) + 1);
	}
	int prefix(int r) const {
		assert(0 <= r && r <= n);
		if (!r) return 0;
		std::size_t p = unsigned(r - 1);
		std::uint32_t result = levels[0][p >> 4][p & 15];
		for (unsigned level = 1; level < levels.size(); ++level) result += levels[level][p >> (4 * (level + 1))][(p >> (4 * level)) & 15];
		return int(result);
	}
};


#line 1 "data_structure/mo_order.hpp"



#line 7 "data_structure/mo_order.hpp"
#include <bit>
#include <cmath>
#line 13 "data_structure/mo_order.hpp"

inline std::vector<int> mo_order(const std::vector<std::pair<int, int>>& ranges, int block_size = 0) {
	assert(ranges.size() <= std::size_t(std::numeric_limits<int>::max()) && block_size >= 0);
	if (ranges.empty()) return {};
	int min_l = ranges[0].first, max_l = min_l, min_r = ranges[0].second, max_r = min_r;
	for (auto [l, r] : ranges) {
		assert(0 <= l && l <= r);
		min_l = std::min(min_l, l), max_l = std::max(max_l, l);
		min_r = std::min(min_r, r), max_r = std::max(max_r, r);
	}
	if (!block_size) block_size = std::max(1, int(std::sqrt((double(max_l) - min_l + 1) * (double(max_r) - min_r + 1) / ranges.size())));
	const int width = std::bit_width(unsigned(max_r - min_r));
	const auto build = [&]<class Key>() {
		std::vector<std::pair<Key, int>> keys;
		keys.reserve(ranges.size());
		for (int i = 0; i < int(ranges.size()); ++i) {
			auto [l, r] = ranges[i];
			Key block = (l - min_l) / block_size;
			unsigned right = block & 1 ? max_r - r : r - min_r;
			keys.emplace_back((block << width) | right, i);
		}
		if (keys.size() < 2048) std::sort(keys.begin(), keys.end());
		else stable_radix_sort<11>(keys, [](const auto &x) { return x.first; });
		std::vector<int> order;
		order.reserve(keys.size());
		for (auto [key, i] : keys) { (void)key; order.push_back(i); }
		return order;
	};
	if (width + std::bit_width(unsigned((max_l - min_l) / block_size)) <= 32)
		return build.template operator()<std::uint32_t>();
	return build.template operator()<std::uint64_t>();
}


#line 14 "data_structure/static_range_inversions.hpp"
#include <numeric>
#pragma push_macro("all")
#undef all
#line 18 "data_structure/static_range_inversions.hpp"
#pragma pop_macro("all")
#line 22 "data_structure/static_range_inversions.hpp"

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


#line 1 "components/fast_io_bulk.hpp"



#line 1 "components/compiler_features.hpp"



#if defined(__x86_64__) || defined(__i386__)
#define CP_X86 1
#else
#define CP_X86 0
#endif
#if CP_X86 && defined(__GNUC__) && !defined(__clang__)
#define CP_GCC_X86 1
#else
#define CP_GCC_X86 0
#endif
#if CP_X86 && (defined(__GNUC__) || defined(__clang__))
#define CP_GNU_X86 1
#else
#define CP_GNU_X86 0
#endif
#if CP_GCC_X86 && defined(__linux__) && defined(__x86_64__)
#define CP_GCC_LINUX64 1
#else
#define CP_GCC_LINUX64 0
#endif


#line 5 "components/fast_io_bulk.hpp"

#line 1 "components/fast_io_output.hpp"



#line 1 "components/fast_io.hpp"



#line 8 "components/fast_io.hpp"
#include <charconv>
#line 11 "components/fast_io.hpp"
#include <cstdio>
#include <cstring>
#include <memory>
#include <stdexcept>
#include <string>
#include <string_view>
#line 18 "components/fast_io.hpp"
#if defined(__unix__) || defined(__APPLE__)
#include <sys/mman.h>
#include <sys/stat.h>
#include <unistd.h>
#endif

namespace fast_io_detail { struct BulkInput; struct BulkOutput; }

class FastInput {
	using byte = unsigned char;
	friend struct fast_io_detail::BulkInput;
	static constexpr std::size_t cap = 1 << 16;
	FILE *file = nullptr;
	std::unique_ptr<char[]> buf;
	const char *current = "", *end = current;
	std::string scratch;
	char local[64];
	void *map = nullptr;
	std::size_t mapped = 0;
	bool refill() {
		if (!file) return false;
		auto n = std::fread(buf.get(), 1, cap, file);
		current = buf.get();
		end = current + n;
		return n;
	}
	bool skip() {
		do {
			while (current != end && byte(*current) <= ' ') ++current;
			if (current != end) return true;
		} while (refill());
		return false;
	}
	static const char *scan(const char *p, const char *end) {
		while (end - p >= 8) {
			std::uint64_t x;
			std::memcpy(&x, p, 8);
			const auto mask = (x - 0x2121212121212121ULL) & ~x & 0x8080808080808080ULL;
			if (mask) {
				if constexpr (std::endian::native == std::endian::little) return p + std::countr_zero(mask) / 8;
				break;
			}
			p += 8;
		}
		while (p != end && byte(*p) > ' ') ++p;
		return p;
	}
public:
	explicit FastInput(FILE *input = stdin) {
#if defined(__unix__) || defined(__APPLE__)
		struct stat st;
		int fd = fileno(input);
		auto offset = ftello(input);
		if (fd >= 0 && offset >= 0 && !fstat(fd, &st) && S_ISREG(st.st_mode) && st.st_size > offset) {
			auto n = st.st_size - offset;
			if (n <= 16384) {
				if (n > off_t(sizeof local)) buf.reset(new char[n]);
				char *p = buf ? buf.get() : local;
				if (pread(fd, p, n, offset) == n) {
					current = p;
					end = p + n;
					return;
				}
			}
			mapped = st.st_size;
			map = mmap(nullptr, mapped, PROT_READ, MAP_PRIVATE, fd, 0);
			if (map != MAP_FAILED) {
				current = static_cast<const char *>(map) + offset;
				end = current + n;
				return;
			}
			map = nullptr;
		}
#endif
		file = input;
		buf.reset(new char[cap]);
	}
	explicit FastInput(std::string_view input) : current(input.empty() ? "" : input.data()), end(current + input.size()) {}
	FastInput(const FastInput &) = delete;
	FastInput &operator=(const FastInput &) = delete;
	~FastInput() {
#if defined(__unix__) || defined(__APPLE__)
		if (map) munmap(map, mapped);
#endif
	}
	std::string_view token() {
		if (!skip()) return {};
		const char *begin = current;
		current = scan(current, end);
		if (current != end || !file) return {begin, std::size_t(current - begin)};
		scratch.assign(begin, end);
		while (refill()) {
			current = scan(current, end);
			scratch.append(buf.get(), current - buf.get());
			if (current != end) break;
		}
		return scratch;
	}
	template <class T>
	bool read(T &value) {
		if constexpr (std::is_integral_v<T> && !std::is_same_v<T, bool>) {
			if (!skip()) return false;
			if constexpr (std::is_unsigned_v<T> && sizeof(T) == 4 && std::endian::native == std::endian::little) {
				if (end - current >= 11) {
					std::uint64_t x;
					std::memcpy(&x, current, 8);
					if (!(((x + 0x4646464646464646ULL) | (x - 0x3030303030303030ULL)) & 0x8080808080808080ULL)) {
						x &= 0x0f0f0f0f0f0f0f0fULL;
						x = (x * 10 + (x >> 8)) & 0x00ff00ff00ff00ffULL;
						x = (x * 100 + (x >> 16)) & 0x0000ffff0000ffffULL;
						std::uint64_t v = std::uint32_t(x * 10000 + (x >> 32));
						int n = 8;
						for (; n < 10 && byte(current[n]) - unsigned('0') < 10; ++n)
							v = v * 10 + (current[n] - '0');
						if (byte(current[n]) <= ' ' && v <= 0xffffffffULL) {
							current += n;
							value = T(v);
							return true;
						}
					}
				}
			}
			T v{};
			auto result = std::from_chars(current, end, v);
			if (result.ec == std::errc{} && (result.ptr != end ? byte(*result.ptr) <= ' ' : !file)) {
				current = result.ptr;
				value = v;
				return true;
			}
		}
		auto s = token();
		if (s.empty()) return false;
		if constexpr (std::is_same_v<T, bool>) {
			assert(s == "0" || s == "1");
			value = s[0] == '1';
		} else if constexpr (std::is_integral_v<T>) {
			auto result = std::from_chars(s.data(), s.data() + s.size(), value);
			assert(result.ec == std::errc{} && result.ptr == s.data() + s.size());
			(void)result;
		} else value = T(s);
		return true;
	}
};

class FastOutput {
	friend struct fast_io_detail::BulkOutput;
	inline static constexpr auto quads = [] {
		std::array<std::array<char, 4>, 10000> table{};
		for (int i = 0; i < 10000; ++i)
			table[i] = {char('0' + i / 1000), char('0' + i / 100 % 10), char('0' + i / 10 % 10), char('0' + i % 10)};
		return table;
	}();
	FILE *file;
	char local[128], *data = local;
	std::unique_ptr<char[]> heap;
	std::size_t cap = sizeof local, length = 0;
	char *reserve(std::size_t n) {
		if (n > cap - length) [[unlikely]] {
			if ((heap || n > 65536 - length) && !flush()) throw std::runtime_error("output failed");
			if (!heap || n > cap) {
				auto size = std::max(n, heap ? 2 * cap : std::size_t(65536) << (n > 65536));
				heap.reset(new char[size]);
				cap = size;
				if (length) std::memcpy(heap.get(), local, length);
				data = heap.get();
			}
		}
		return data + length;
	}

public:
	explicit FastOutput(FILE *output = stdout) : file(output) {}
	FastOutput(const FastOutput &) = delete;
	FastOutput &operator=(const FastOutput &) = delete;
	~FastOutput() { flush(); }
	bool flush() {
		std::size_t offset = 0;
		while (offset < length) {
			auto n = std::fwrite(data + offset, 1, length - offset, file);
			if (!n) {
				std::memmove(data, data + offset, length - offset);
				length -= offset;
				return false;
			}
			offset += n;
		}
		length = 0;
		return std::fflush(file) == 0;
	}
	void write(char c) { *reserve(1) = c; ++length; }
	void write(__uint128_t value) {
		if (value <= UINT64_MAX) return write(std::uint64_t(value));
		write(value / 10000);
		write(std::string_view(quads[value % 10000].data(), 4));
	}
	void write(__int128_t value) {
		__uint128_t mag = __uint128_t(value);
		if (value < 0) write('-'), mag = 0 - mag;
		write(mag);
	}
	void write(std::string_view s) {
		char *out = reserve(s.size());
		if (!s.empty()) std::memcpy(out, s.data(), s.size());
		length += s.size();
	}
	template <class T> requires std::is_integral_v<T>
	void write(T value) {
		char *out = reserve(32);
		if constexpr (std::is_same_v<T, bool>) *out = '0' + value, ++length;
		else if constexpr (std::is_unsigned_v<T> && sizeof(T) == 4) {
			char *p = out;
			if (value >= 100000000) {
				auto high = value / 100000000, low = value % 100000000;
				p = std::to_chars(p, p + 2, high).ptr;
				std::memcpy(p, quads[low / 10000].data(), 4);
				std::memcpy(p + 4, quads[low % 10000].data(), 4);
				p += 8;
			} else if (value >= 10000) {
				p = std::to_chars(p, p + 4, value / 10000).ptr;
				std::memcpy(p, quads[value % 10000].data(), 4);
				p += 4;
			} else p = std::to_chars(p, p + 4, value).ptr;
			length += p - out;
		} else length += std::to_chars(out, out + 32, value).ptr - out;
	}
	template <class T> requires requires(const T &value, char *out) { value.decimal_capacity(); value.to_chars(out); }
	void write(const T &value) {
		char *out = reserve(value.decimal_capacity());
		length += value.to_chars(out) - out;
	}
	template <class T>
	void println(const T &value) { write(value); write('\n'); }
};


#line 7 "components/fast_io_output.hpp"

namespace fast_io_detail {
struct BulkOutput {
	static char *small(char *out, std::uint32_t value) {
		unsigned n = 1 + (value >= 10) + (value >= 100) + (value >= 1000);
		if constexpr (std::endian::native == std::endian::little) {
			std::uint32_t word;
			std::memcpy(&word, FastOutput::quads[value].data(), 4);
			word >>= (4 - n) * 8;
			std::memcpy(out, &word, 4);
		} else std::memcpy(out, FastOutput::quads[value].data() + 4 - n, n);
		return out + n;
	}
	static char *number(char *out, std::uint32_t value) {
		if (value >= 100000000) {
			out = small(out, value / 100000000);
			value %= 100000000;
			std::memcpy(out, FastOutput::quads[value / 10000].data(), 4);
			std::memcpy(out + 4, FastOutput::quads[value % 10000].data(), 4);
			return out + 8;
		}
		if (value >= 10000) {
			out = small(out, value / 10000);
			std::memcpy(out, FastOutput::quads[value % 10000].data(), 4);
			return out + 4;
		}
		return small(out, value);
	}
	template<std::size_t Fields, class Read>
#if defined(__GNUC__) || defined(__clang__)
	[[gnu::noinline]]
#endif
	static void records(FastOutput &out, std::size_t count, Read read) {
		constexpr auto bytes = 11 * Fields;
		constexpr auto block = std::max<std::size_t>(1, (1 << 16) / bytes);
		for (std::size_t base = 0; base < count;) {
			const auto n = std::min(count - base, block);
			char *begin = out.reserve(n * bytes), *p = begin;
			for (std::size_t i = 0; i < n; ++i) {
				auto values = read(base + i);
				for (std::size_t j = 0; j < Fields; ++j) {
					p = number(p, std::uint32_t(values[j]));
					*p++ = j + 1 == Fields ? '\n' : ' ';
				}
			}
			out.length += p - begin;
			base += n;
		}
	}
	static void write(FastOutput &out, std::string_view text) {
		if (text.size() <= (1 << 16)) return out.write(text);
		if (out.length && !out.flush()) throw std::runtime_error("output failed");
		std::size_t done = 0;
		while (done < text.size()) {
			const auto written = std::fwrite(text.data() + done, 1, text.size() - done, out.file);
			if (!written) throw std::runtime_error("output failed");
			done += written;
		}
	}
};

}

template<std::size_t Fields, class Read>
void write_unsigned_records(FastOutput &output, std::size_t count, Read read) {
	static_assert(Fields > 0 && Fields <= std::numeric_limits<std::size_t>::max() / 11);
	fast_io_detail::BulkOutput::records<Fields>(output, count, std::move(read));
}


#line 8 "components/fast_io_bulk.hpp"
#include <span>
#line 10 "components/fast_io_bulk.hpp"

#if CP_GCC_LINUX64
#include <immintrin.h>
#pragma GCC push_options
_Pragma("GCC target(\"avx2\")")
#pragma GCC optimize("O3")
namespace fast_io_detail {
struct BulkInput {
	alignas(32) static inline constexpr auto rows = [] {
		std::array<std::array<unsigned char, 16>, 11> r{};
		for (int n = 0; n <= 10; ++n)
			for (int i = 0; i < 16; ++i) r[n][i] = i < 16 - n ? 128 : i - (16 - n);
		return r;
	}();
	static constexpr std::size_t kChunk = 1 << 17, kCapacity = kChunk / 4 + 66;

	static unsigned separators(__m256i bytes) {
		return unsigned(_mm256_movemask_epi8(_mm256_cmpeq_epi8(_mm256_max_epu8(bytes, _mm256_set1_epi8(' ')), _mm256_set1_epi8(' '))));
	}

	template <bool Signed = false>
	[[gnu::always_inline]] static __m256i two(const char *&p, __m256i &invalid, unsigned *signs = nullptr) {
		const auto bytes = _mm256_loadu_si256(reinterpret_cast<const __m256i *>(p));
		const unsigned sep = separators(bytes), a = std::countr_zero(sep), b = std::countr_zero(sep & (sep - 1));
		unsigned n0 = 0, n1 = 0;
		if constexpr (Signed) {
			if (a < 1 || a > 11 || b <= a + 1 || b - a - 1 > 11) [[unlikely]] {
				invalid = _mm256_set1_epi32(-1);
				p += std::min(b + 1, 32u);
				*signs = 0;
				return _mm256_setzero_si256();
			}
			n0 = p[0] == '-', n1 = p[a + 1] == '-';
			*signs = n0 | (n1 << 1);
		}
		if (a < n0 + 1 || a - n0 > 10 || b <= a + n1 + 1 || b - a - n1 - 1 > 10) [[unlikely]] {
			invalid = _mm256_set1_epi32(-1);
			p += std::min(b + 1, 32u);
			return _mm256_setzero_si256();
		}
		auto window = bytes;
		if constexpr (Signed) window = _mm256_set_m128i(_mm_loadu_si128(reinterpret_cast<const __m128i *>(p + a + 1 + n1)), _mm_loadu_si128(reinterpret_cast<const __m128i *>(p + n0)));
		else window = _mm256_inserti128_si256(bytes, _mm_loadu_si128(reinterpret_cast<const __m128i *>(p + a + 1)), 1);
		const auto control = _mm256_set_m128i(_mm_loadu_si128(reinterpret_cast<const __m128i *>(rows[b - a - n1 - 1].data())),
			_mm_loadu_si128(reinterpret_cast<const __m128i *>(rows[a - n0].data())));
		const auto digits = _mm256_shuffle_epi8(_mm256_sub_epi8(window, _mm256_set1_epi8('0')), control);
		invalid = _mm256_or_si256(invalid, _mm256_subs_epu8(digits, _mm256_set1_epi8(9)));
		p += b + 1;
		return _mm256_madd_epi16(_mm256_maddubs_epi16(digits, _mm256_set1_epi16(0x010a)), _mm256_set1_epi32(0x00010064));
	}

	template <bool Signed = false>
	static std::uint32_t one(const char *&p, bool &bad) {
		bool negative = false;
		if constexpr (Signed) negative = *p == '-', p += negative;
		const auto bytes = _mm_loadu_si128(reinterpret_cast<const __m128i *>(p));
		const auto spaces = _mm_cmpeq_epi8(_mm_max_epu8(bytes, _mm_set1_epi8(' ')), _mm_set1_epi8(' '));
		const unsigned n = std::countr_zero(unsigned(_mm_movemask_epi8(spaces)) | 0x10000u);
		if (n < 1 || n > 10) [[unlikely]] {
			bad = true;
			p += std::min(n + 1, 16u);
			return 0;
		}
		const auto digits = _mm_shuffle_epi8(_mm_sub_epi8(bytes, _mm_set1_epi8('0')),
			_mm_loadu_si128(reinterpret_cast<const __m128i *>(rows[n].data())));
		const auto invalid = _mm_subs_epu8(digits, _mm_set1_epi8(9));
		bad |= !_mm_testz_si128(invalid, invalid);
		const auto groups = _mm_madd_epi16(_mm_maddubs_epi16(digits, _mm_set1_epi16(0x010a)), _mm_set1_epi32(0x00010064));
		const auto halves = _mm_madd_epi16(_mm_packus_epi32(groups, groups), _mm_set1_epi32(0x00012710));
		const std::uint64_t value = std::uint64_t(unsigned(_mm_cvtsi128_si32(halves))) * 100000000 + unsigned(_mm_extract_epi32(halves, 1));
		if constexpr (Signed) bad |= value > 2147483647ULL + negative;
		else bad |= value > 0xffffffffULL;
		p += n + 1;
		return negative ? 0u - std::uint32_t(value) : std::uint32_t(value);
	}

	static const char *after_separator(const char *p) {
		const unsigned mask = separators(_mm256_loadu_si256(reinterpret_cast<const __m256i *>(p)));
		return mask ? p + std::countr_zero(mask) + 1 : nullptr;
	}

	template <bool Signed = false>
	static std::size_t lockstep(const char *(&streams)[4], const char *const (&end)[4], unsigned *const (&out)[4], __m256i &invalid) {
		const char *p[4] = {streams[0], streams[1], streams[2], streams[3]};
		std::size_t done = 0;
		for (;;) {
			std::ptrdiff_t left = end[0] - p[0];
			for (int k = 1; k < 4; ++k) left = std::min(left, end[k] - p[k]);
			const auto steps = std::min(left / 33, std::ptrdiff_t((kCapacity - done) / 2));
			if (steps <= 0) break;
			for (auto j = steps; j; --j, done += 2) {
				unsigned signs0 = 0, signs1 = 0, signs2 = 0, signs3 = 0;
				const auto g0 = two<Signed>(p[0], invalid, &signs0), g1 = two<Signed>(p[1], invalid, &signs1), g2 = two<Signed>(p[2], invalid, &signs2), g3 = two<Signed>(p[3], invalid, &signs3);
				const auto k = _mm256_set1_epi32(0x00012710);
				const auto h01 = _mm256_castsi256_ps(_mm256_madd_epi16(_mm256_packus_epi32(g0, g1), k));
				const auto h23 = _mm256_castsi256_ps(_mm256_madd_epi16(_mm256_packus_epi32(g2, g3), k));
				const auto high = _mm256_castps_si256(_mm256_shuffle_ps(h01, h23, 0x88));
				const auto low = _mm256_castps_si256(_mm256_shuffle_ps(h01, h23, 0xdd));
				auto max_high = _mm256_set1_epi32(42), max_low = _mm256_set1_epi32(94967295);
				auto signs = _mm256_setzero_si256();
				if constexpr (Signed) {
					signs = _mm256_setr_epi32(signs0 & 1, signs1 & 1, signs2 & 1, signs3 & 1, signs0 >> 1, signs1 >> 1, signs2 >> 1, signs3 >> 1);
					max_high = _mm256_set1_epi32(21), max_low = _mm256_add_epi32(_mm256_set1_epi32(47483647), signs);
				}
				const auto overflow = _mm256_or_si256(_mm256_cmpgt_epi32(high, max_high),
					_mm256_and_si256(_mm256_cmpeq_epi32(high, max_high), _mm256_cmpgt_epi32(low, max_low)));
				invalid = _mm256_or_si256(invalid, overflow);
				auto value = _mm256_add_epi32(_mm256_mullo_epi32(high, _mm256_set1_epi32(100000000)), low);
				if constexpr (Signed) {
					const auto mask = _mm256_sub_epi32(_mm256_setzero_si256(), signs);
					value = _mm256_sub_epi32(_mm256_xor_si256(value, mask), mask);
				}
				const auto q = _mm256_permutevar8x32_epi32(value, _mm256_setr_epi32(0, 4, 1, 5, 2, 6, 3, 7));
				const auto q01 = _mm256_castsi256_si128(q), q23 = _mm256_extracti128_si256(q, 1);
				_mm_storel_epi64(reinterpret_cast<__m128i *>(out[0] + done), q01);
				_mm_storeh_pd(reinterpret_cast<double *>(out[1] + done), _mm_castsi128_pd(q01));
				_mm_storel_epi64(reinterpret_cast<__m128i *>(out[2] + done), q23);
				_mm_storeh_pd(reinterpret_cast<double *>(out[3] + done), _mm_castsi128_pd(q23));
			}
		}
		for (int k = 0; k < 4; ++k) streams[k] = p[k];
		return done;
	}

	template <bool Signed = false, class Emit>
	static std::size_t chunk_blocks(const char *&p, const char *limit, std::size_t count, unsigned *const (&out)[4], Emit &&emit) {
		const auto bytes = std::min({kChunk, 2 * (count - 32), std::size_t(limit - p) - 64}) & ~std::size_t(3);
		const std::size_t stream = bytes / 4;
		const char *p1 = after_separator(p + stream), *p2 = after_separator(p + 2 * stream);
		const char *p3 = after_separator(p + 3 * stream), *last = after_separator(p + bytes);
		if (!p1 || !p2 || !p3 || !last) return 0;
		const char *s[4] = {p, p1, p2, p3}, *const end[4] = {p1, p2, p3, last};
		auto invalid = _mm256_setzero_si256();
		const auto done = lockstep<Signed>(s, end, out, invalid);
		bool bad = !_mm256_testz_si256(invalid, invalid);
		std::size_t n[4];
		for (int k = 0; k < 4; ++k) {
			n[k] = done;
			while (s[k] < end[k] && n[k] < kCapacity) out[k][n[k]++] = one<Signed>(s[k], bad);
			bad |= s[k] != end[k];
		}
		const auto parsed = n[0] + n[1] + n[2] + n[3];
		if (bad || parsed > count) return 0;
		for (int k = 0; k < 4; ++k) emit(out[k], n[k]);
		p = last;
		return parsed;
	}

	static std::size_t chunk(const char *&p, const char *limit, unsigned *dst, std::size_t count, unsigned *scratch) {
		unsigned *const out[4] = {dst, scratch, scratch + kCapacity, scratch + 2 * kCapacity};
		bool first = true;
		unsigned *next = dst;
		return chunk_blocks(p, limit, count, out, [&](const unsigned *values, std::size_t n) {
			if (!first) std::memcpy(next, values, n * sizeof(unsigned));
			first = false;
			next += n;
		});
	}

	template <bool Signed = false, class Emit>
	static void read_blocks(FastInput &in, std::size_t count, Emit emit) {
		std::unique_ptr<unsigned[]> scratch;
		std::size_t done = 0;
		bool chunks = true;
		while (done < count) {
			const char *p = in.current;
			while (p != in.end && static_cast<unsigned char>(*p) <= ' ') ++p;
			while (chunks && count - done >= 1024 && in.end - p >= 1088) {
				const auto stride = std::min(kCapacity, count / 4 * 2 + 66);
				if (!scratch) scratch = std::make_unique_for_overwrite<unsigned[]>(4 * stride);
				unsigned *const out[4] = {scratch.get(), scratch.get() + stride, scratch.get() + 2 * stride, scratch.get() + 3 * stride};
				const auto parsed = chunk_blocks<Signed>(p, in.end, count - done, out, emit);
				if (!parsed) {
					chunks = false;
					break;
				}
				done += parsed;
			}
			unsigned tail[64];
			std::size_t used = 0;
			while (!Signed && done + 2 <= count && in.end - p >= 32) {
				const char *next = p;
				auto invalid = _mm256_setzero_si256();
				const auto groups = two(next, invalid);
				if (!_mm256_testz_si256(invalid, invalid)) break;
				const auto halves = _mm256_madd_epi16(_mm256_packus_epi32(groups, groups), _mm256_set1_epi32(0x00012710));
				const unsigned h0 = _mm256_extract_epi32(halves, 0), l0 = _mm256_extract_epi32(halves, 1);
				const unsigned h1 = _mm256_extract_epi32(halves, 4), l1 = _mm256_extract_epi32(halves, 5);
				if (h0 > 42 || (h0 == 42 && l0 > 94967295) || h1 > 42 || (h1 == 42 && l1 > 94967295)) break;
				tail[used++] = h0 * 100000000 + l0;
				tail[used++] = h1 * 100000000 + l1;
				if (used == 64) {
					emit(tail, used);
					used = 0;
				}
				done += 2;
				p = next;
			}
			if (used) emit(tail, used);
			in.current = p;
			if (done < count) {
				std::conditional_t<Signed, std::int32_t, unsigned> value = 0;
				in.read(value);
				emit(reinterpret_cast<unsigned *>(&value), 1);
				++done;
			}
		}
	}

	static void read(FastInput &in, unsigned *out, std::size_t count) {
		read_blocks(in, count, [&](const unsigned *values, std::size_t n) {
			std::memcpy(out, values, n * sizeof(unsigned));
			out += n;
		});
	}

};
}
#pragma GCC pop_options
#endif


namespace fast_io_detail {
#if CP_GCC_LINUX64
inline bool bulk_available() {
#if defined(__AVX2__)
	return true;
#else
	return __builtin_cpu_supports("avx2");
#endif
}
#endif
template <class Emit, class T, std::size_t... I>
void emit_record(Emit &emit, const T *values, std::index_sequence<I...>) {
	emit(values[I]...);
}
}

template <class Emit>
void read_unsigned_blocks(FastInput &input, std::size_t count, Emit emit) {
#if CP_GCC_LINUX64
	if (fast_io_detail::bulk_available()) {
		fast_io_detail::BulkInput::read_blocks(input, count, emit);
		return;
	}
#endif
	std::uint32_t values[64];
	while (count) {
		const auto n = std::min<std::size_t>(count, 64);
		for (std::size_t i = 0; i < n; ++i) input.read(values[i]);
		emit(values, n);
		count -= n;
	}
}

inline void read_unsigned(FastInput &input, std::span<std::uint32_t> out) {
	read_unsigned_blocks(input, out.size(), [&](const std::uint32_t *values, std::size_t count) {
		std::memcpy(out.data(), values, count * sizeof(std::uint32_t));
		out = out.subspan(count);
	});
}

template <std::size_t Fields, class Emit>
void read_unsigned_records(FastInput &input, std::size_t count, Emit emit) {
	static_assert(Fields > 0);
	if (count > std::numeric_limits<std::size_t>::max() / Fields) throw std::length_error("input size");
	std::array<std::uint32_t, Fields> pending;
	std::size_t used = 0;
	constexpr auto indices = std::make_index_sequence<Fields>();
	read_unsigned_blocks(input, count * Fields, [&](const std::uint32_t *values, std::size_t n) {
		std::size_t i = 0;
		if (used) {
			while (used < Fields && i < n) pending[used++] = values[i++];
			if (used == Fields) {
				fast_io_detail::emit_record(emit, pending.data(), indices);
				used = 0;
			}
		}
		for (; i < n && n - i >= Fields; i += Fields) fast_io_detail::emit_record(emit, values + i, indices);
		while (i < n) pending[used++] = values[i++];
	});
}

template <class Emit>
void read_signed_blocks(FastInput &input, std::size_t count, Emit emit) {
#if CP_GCC_LINUX64
	if (fast_io_detail::bulk_available()) {
		fast_io_detail::BulkInput::read_blocks<true>(input, count, [&](const unsigned *values, std::size_t n) {
			emit(reinterpret_cast<const std::int32_t *>(values), n);
		});
		return;
	}
#endif
	std::int32_t values[64];
	while (count) {
		const auto n = std::min<std::size_t>(count, 64);
		for (std::size_t i = 0; i < n; ++i) input.read(values[i]);
		emit(values, n);
		count -= n;
	}
}

template <std::size_t Fields, class Emit>
void read_signed_records(FastInput &input, std::size_t count, Emit emit) {
	static_assert(Fields > 0);
	if (count > std::numeric_limits<std::size_t>::max() / Fields) throw std::length_error("input size");
	std::array<std::int32_t, Fields> pending;
	std::size_t used = 0;
	constexpr auto indices = std::make_index_sequence<Fields>();
	read_signed_blocks(input, count * Fields, [&](const std::int32_t *values, std::size_t n) {
		std::size_t i = 0;
		if (used) {
			while (used < Fields && i < n) pending[used++] = values[i++];
			if (used == Fields) {
				fast_io_detail::emit_record(emit, pending.data(), indices);
				used = 0;
			}
		}
		for (; i < n && n - i >= Fields; i += Fields) fast_io_detail::emit_record(emit, values + i, indices);
		while (i < n) pending[used++] = values[i++];
	});
}


#line 5 "test/mo_inversions.test.cpp"

int main() {
	FastInput input;
	FastOutput output;
	int n = 0, q = 0;
	input.read(n), input.read(q);
	std::vector<int> a(n);
	std::size_t position = 0;
	read_unsigned_records<1>(input, n, [&](std::uint32_t value) { a[position++] = value; });
	std::vector<std::pair<int, int>> ranges(q);
	position = 0;
	read_unsigned_records<2>(input, q, [&](std::uint32_t l, std::uint32_t r) { ranges[position++] = {int(l), int(r)}; });
	auto answer = static_range_inversion_counts(a, ranges);
	for (auto x : answer) output.println(x);
}
