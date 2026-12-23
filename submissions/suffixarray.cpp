#line 1 "test/suffix_tree_array.test.cpp"
#define PROBLEM "https://judge.yosupo.jp/problem/suffixarray"
#line 1 "string/suffix_tree.hpp"



#line 1 "string/suffix_array.hpp"



#line 1 "components/radix_sort.hpp"



#include <algorithm>
#include <array>
#include <cstddef>
#include <cstdint>
#include <type_traits>
#include <utility>
#include <vector>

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


#line 1 "components/suffix_array.hpp"



#line 6 "components/suffix_array.hpp"
#include <bit>
#line 1 "components/assert.hpp"



#include <cassert>
#ifndef assert
// oj-bundle may omit a repeated <cassert>.
#include <assert.h>
#endif


#line 9 "components/suffix_array.hpp"
#include <limits>
#include <numeric>
#include <string_view>
#line 14 "components/suffix_array.hpp"
#if defined(__x86_64__) && (defined(__GNUC__) || defined(__clang__))
#include <immintrin.h>
#endif

#if defined(__GNUC__) && !defined(__clang__)
#pragma GCC push_options
#pragma GCC optimize("O3")
#endif

namespace suffix_array_detail {
#if defined(__x86_64__) && (defined(__GNUC__) || defined(__clang__))
__attribute__((target("avx2"))) inline void byte_seeds(const unsigned char *s, int n, std::vector<int> &seeds, std::vector<unsigned char> &marked) {
	seeds.push_back(n), marked[n] = 1;
	bool right = true;
	int end = n;
	const auto sign = _mm256_set1_epi8(static_cast<char>(0x80));
	while (end >= 33) {
		int begin = end - 32;
		auto a = _mm256_loadu_si256(reinterpret_cast<const __m256i *>(s + begin));
		auto next = _mm256_loadu_si256(reinterpret_cast<const __m256i *>(s + begin + 1));
		auto previous = _mm256_loadu_si256(reinterpret_cast<const __m256i *>(s + begin - 1));
		auto biased = _mm256_xor_si256(a, sign);
		std::uint32_t equal = _mm256_movemask_epi8(_mm256_cmpeq_epi8(a, next));
		std::uint32_t small = _mm256_movemask_epi8(_mm256_cmpgt_epi8(_mm256_xor_si256(next, sign), biased));
		if (right) small |= equal & 0x80000000U;
		for (int shift : {1, 2, 4, 8, 16}) {
			small |= equal & (small >> shift);
			equal &= equal >> shift;
		}
		std::uint32_t selected = small & std::uint32_t(_mm256_movemask_epi8(_mm256_cmpgt_epi8(_mm256_xor_si256(previous, sign), biased)));
		while (selected) {
			int bit = 31 - std::countl_zero(selected), p = begin + bit;
			seeds.push_back(p), marked[p] = 1;
			selected ^= std::uint32_t(1) << bit;
		}
		right = small & 1;
		end = begin;
	}
	for (int i = end - 1; i > 0; --i) {
		bool current = s[i] < s[i + 1] || (s[i] == s[i + 1] && right);
		if (current && s[i - 1] > s[i]) seeds.push_back(i), marked[i] = 1;
		right = current;
	}
}
#endif
template<class Sequence>
bool prefix_order(const Sequence &s, int n, int alphabet, const std::vector<int> &seeds, std::vector<int> &ordered) {
	if (seeds.size() <= 64 || alphabet > 257) return false;
	int bits = std::bit_width(unsigned(alphabet - 1)), position_bits = std::bit_width(unsigned(n));
	int length = (64 - position_bits) / bits;
	std::uint64_t position_mask = (std::uint64_t(1) << position_bits) - 1;
	auto key_at = [&](int p) {
		std::uint64_t key = 0;
		for (int k = 0; k < length; ++k) key = (key << bits) | (k < n - p ? unsigned(s[p + k]) : 0);
		return key;
	};
	std::array<std::uint64_t, 128> sample;
	int sample_size = std::min(128, static_cast<int>(seeds.size()));
	for (int i = 0; i < sample_size; ++i) sample[i] = key_at(seeds[i]);
	std::sort(sample.begin(), sample.begin() + sample_size);
	for (int i = 1; i < sample_size; ++i) if (sample[i] == sample[i - 1]) return false;
	std::vector<std::uint64_t> entries(seeds.size()), scratch(seeds.size());
	for (std::size_t i = 0; i < seeds.size(); ++i) entries[i] = (key_at(seeds[i]) << position_bits) | unsigned(n - seeds[i]);
	int first_shift = std::max(position_bits, bits * length + position_bits - 33);
	for (int shift = first_shift; shift < bits * length + position_bits; shift += 11) {
		std::array<int, 2048> count{};
		for (auto entry : entries) ++count[(entry >> shift) & 2047];
		int total = 0;
		for (int &value : count) { int next = total + value; value = total; total = next; }
		for (auto entry : entries) scratch[count[(entry >> shift) & 2047]++] = entry;
		entries.swap(scratch);
	}
	for (std::size_t first = 0; first < entries.size();) {
		std::size_t last = first + 1;
		while (last < entries.size() && (entries[last] >> first_shift) == (entries[first] >> first_shift)) ++last;
		if (last - first > 64) return false;
		std::sort(entries.begin() + first, entries.begin() + last);
		for (std::size_t i = first + 1; i < last; ++i) if ((entries[i] >> position_bits) == (entries[i - 1] >> position_bits)) return false;
		first = last;
	}
	ordered.resize(seeds.size());
	for (std::size_t i = 0; i < entries.size(); ++i) ordered[i] = n - static_cast<int>(entries[i] & position_mask);
	return true;
}

template<class Sequence>
std::vector<int> encoded_sort(const Sequence &s, int n, int alphabet) {
	std::vector<int> sa(std::size_t(n) + 1);
	if (n < 16) {
		std::iota(sa.begin(), sa.end(), 0);
		std::sort(sa.begin(), sa.end(), [&](int a, int b) {
			while (a < n && b < n && s[a] == s[b]) ++a, ++b;
			return a != n ? b != n && s[a] < s[b] : b != n;
		});
		return sa;
	}
	std::vector<unsigned char> is_seed(std::size_t(n) + 1);
	std::vector<int> seeds;
	seeds.reserve(n / 2 + 1);
	bool gathered = false;
#if defined(__x86_64__) && (defined(__GNUC__) || defined(__clang__))
	if constexpr (std::is_same_v<Sequence, std::vector<unsigned char>>) {
		if (n >= 64 && __builtin_cpu_supports("avx2")) {
			byte_seeds(s.data(), n, seeds, is_seed);
			gathered = true;
		}
	}
#endif
	if (!gathered) {
		bool next = true;
		for (int i = n - 1; i >= 0; --i) {
			bool current = s[i] == s[i + 1] ? next : s[i] < s[i + 1];
			if (!current && next) seeds.push_back(i + 1), is_seed[i + 1] = 1;
			next = current;
		}
	}
	std::reverse(seeds.begin(), seeds.end());
	std::vector<std::size_t> ends(alphabet), work(alphabet);
	for (std::size_t i = 0; i < sa.size(); ++i) ++ends[s[i]];
	std::partial_sum(ends.begin(), ends.end(), ends.begin());
	auto induce = [&](const std::vector<int> &ordered) {
		std::fill(sa.begin(), sa.end(), 0);
		work = ends;
		for (auto i = ordered.rbegin(); i != ordered.rend(); ++i) if (*i != n) sa[--work[s[*i]]] = *i + 1;
		work[0] = 0;
		std::copy(ends.begin(), ends.end() - 1, work.begin() + 1);
		int last = n;
		if (s[n - 2] < s[n - 1]) last = -last;
		sa[work[s[n - 1]]++] = last;
		for (std::size_t i = 1; i < sa.size(); ++i) {
			int p = sa[i];
			if (p > 1) {
				int j = p - 2, c = s[j], v = j + 1;
				if (!j || s[j - 1] < c) v = -v;
				sa[work[c]++] = v;
			}
		}
		work = ends;
		for (int i = n; i > 0; --i) {
			int p = sa[i];
			sa[i] = (p < 0 ? -p : p) - 1;
			if (p < -1) {
				int j = -p - 2, c = s[j], v = j + 1;
				if (j && s[j - 1] <= c) v = -v;
				sa[--work[c]] = v;
			}
		}
		sa[0] = n;
	};
	std::vector<int> ordered;
	int used = alphabet;
	while (used > 1 && ends[used - 1] == ends[used - 2]) --used;
	if (prefix_order(s, n, used, seeds, ordered)) { induce(ordered); return sa; }
	induce(seeds);
	int m = static_cast<int>(seeds.size());
	std::vector<int> sorted;
	sorted.reserve(m);
	for (int p : sa) if (is_seed[p]) sorted.push_back(p);
	std::vector<int> names(std::size_t(n) / 2 + 1);
	for (int i = 0; i + 1 < m; ++i) names[seeds[i] >> 1] = seeds[i + 1] - seeds[i] + 1;
	names[n >> 1] = 1;
	int rank = -1, previous = -1, previous_length = 0;
	for (int p : sorted) {
		int length = names[p >> 1];
		bool different = previous < 0 || length != previous_length;
		if (!different) for (int k = 0; k < length; ++k) if (s[p + k] != s[previous + k]) { different = true; break; }
		rank += different;
		names[p >> 1] = rank;
		previous = p, previous_length = length;
	}
	std::vector<int> reduced(m), order(m);
	for (int i = 0; i < m; ++i) reduced[i] = names[seeds[i] >> 1];
	if (rank + 1 == m) for (int i = 0; i < m; ++i) order[reduced[i]] = i;
	else order = encoded_sort(reduced, m - 1, rank + 1);
	for (int i = 0; i < m; ++i) sorted[i] = seeds[order[i]];
	induce(sorted);
	return sa;
}

template<class Sequence>
std::vector<int> induced_sort(const Sequence &s, int upper) {
	struct Encoded {
		const Sequence &value;
		int n;
		int operator[](int i) const { return i == n ? 0 : value[i] + 1; }
	};
	int n = static_cast<int>(s.size());
	if (n < 2) return n ? std::vector<int>{0} : std::vector<int>{};
	int common = 1;
	while (common < n && s[common] == s[0]) ++common;
	if (common == n) {
		std::vector<int> sa(n);
		std::iota(sa.rbegin(), sa.rend(), 0);
		return sa;
	}
	auto sa = encoded_sort(Encoded{s, n}, n, upper + 2);
	sa.erase(sa.begin());
	return sa;
}

template <bool Signed, class Sequence>
std::vector<int> byte_sequence(const Sequence &s) {
	assert(s.size() <= std::size_t(std::numeric_limits<int>::max()));
	if (s.empty()) return {};
	std::array<int, 256> codes{};
	for (unsigned char c : s) codes[c] = 1;
	int alphabet = 0;
	for (int i = 0; i < 256; ++i) {
		int &code = codes[i ^ (Signed ? 128 : 0)];
		if (code) code = ++alphabet;
	}
	int n = static_cast<int>(s.size());
	if (alphabet == 1) {
		std::vector<int> sa(n);
		std::iota(sa.rbegin(), sa.rend(), 0);
		return sa;
	}
	auto build = [&]<class Symbol>() {
		std::vector<Symbol> text(s.size() + 1);
		for (int i = 0; i < n; ++i) text[i] = static_cast<Symbol>(codes[static_cast<unsigned char>(s[i])]);
		auto sa = encoded_sort(text, n, alphabet + 1);
		sa.erase(sa.begin());
		return sa;
	};
	return alphabet < 256 ? build.template operator()<unsigned char>() : build.template operator()<std::uint16_t>();
}

inline std::vector<int> bytes(std::string_view s) { return byte_sequence<false>(s); }
}

#if defined(__GNUC__) && !defined(__clang__)
#pragma GCC pop_options
#endif


#line 6 "string/suffix_array.hpp"
#include <span>
#line 8 "string/suffix_array.hpp"

inline std::vector<int> suffix_array(std::string_view s) { return suffix_array_detail::bytes(s); }

namespace suffix_array_detail {
template <class Sequence>
std::vector<int> ordered(const Sequence &s) {
	assert(s.size() <= std::size_t(std::numeric_limits<int>::max()));
	using T = typename Sequence::value_type;
	if constexpr (std::is_integral_v<T> && sizeof(T) == 1) {
		if (s.size() > 256) return byte_sequence<std::is_signed_v<T>>(s);
	}
	std::vector<int> order(s.size()), ranks(s.size());
	std::iota(order.begin(), order.end(), 0);
	radix_sort_detail::sort_by_key<11>(order, [&](int i) -> decltype(auto) { return s[i]; });
	int rank = 0;
	for (std::size_t i = 0; i < order.size(); ++i) {
		if (i && s[order[i - 1]] < s[order[i]]) ++rank;
		ranks[order[i]] = rank;
	}
	if (!order.empty() && rank == int(order.size()) - 1) return order;
	return suffix_array_detail::induced_sort(ranks, rank);
}
}

template <class T, class Allocator>
std::vector<int> suffix_array(const std::vector<T, Allocator> &s) { return suffix_array_detail::ordered(s); }

template <class T, std::size_t Extent>
std::vector<int> suffix_array(std::span<T, Extent> s) { return suffix_array_detail::ordered(s); }

template <class T, std::size_t Extent> requires std::is_same_v<std::remove_const_t<T>, int>
std::vector<int> suffix_array(std::span<T, Extent> s, int upper) {
	assert(upper >= 0 && s.size() <= std::size_t(std::numeric_limits<int>::max()));
	for ([[maybe_unused]] int x : s) assert(0 <= x && x <= upper);
	if (upper > std::numeric_limits<int>::max() - 2 || std::size_t(upper) > s.size()) return suffix_array(s);
	return suffix_array_detail::induced_sort(s, upper);
}

inline std::vector<int> suffix_array(const std::vector<int> &s, int upper) {
	return suffix_array(std::span<const int>(s), upper);
}

template <class Allocator>
std::vector<int> suffix_array(const std::vector<int, Allocator> &s, int upper) {
	return suffix_array(std::span<const int>(s.data(), s.size()), upper);
}


#line 1 "components/sequence_compare.hpp"



#line 7 "components/sequence_compare.hpp"
#include <cstring>
#line 9 "components/sequence_compare.hpp"
#if defined(__x86_64__)
#include <immintrin.h>
#endif

namespace sequence_compare_detail {
#if defined(__x86_64__)
inline bool has_avx2() {
#if defined(__AVX2__)
	return true;
#else
	return __builtin_cpu_supports("avx2");
#endif
}

__attribute__((target("avx2"))) inline std::size_t forward_avx2(const unsigned char *a, const unsigned char *b, std::size_t size) {
	std::size_t i = 0;
	for (; size - i >= 32; i += 32) {
		auto x = _mm256_loadu_si256(reinterpret_cast<const __m256i *>(a + i));
		auto y = _mm256_loadu_si256(reinterpret_cast<const __m256i *>(b + i));
		auto difference = ~std::uint32_t(_mm256_movemask_epi8(_mm256_cmpeq_epi8(x, y)));
		if (difference) return i + std::countr_zero(difference);
	}
	while (i < size && a[i] == b[i]) ++i;
	return i;
}

__attribute__((target("avx2"))) inline std::size_t backward_avx2(const unsigned char *a, const unsigned char *b, std::size_t size) {
	std::size_t i = 0;
	for (; size - i >= 32; i += 32) {
		auto x = _mm256_loadu_si256(reinterpret_cast<const __m256i *>(a - i - 32));
		auto y = _mm256_loadu_si256(reinterpret_cast<const __m256i *>(b - i - 32));
		auto difference = ~std::uint32_t(_mm256_movemask_epi8(_mm256_cmpeq_epi8(x, y)));
		if (difference) return i + std::countl_zero(difference);
	}
	while (i < size && a[-std::ptrdiff_t(i) - 1] == b[-std::ptrdiff_t(i) - 1]) ++i;
	return i;
}
#endif

template<bool Vectorize = true, class T>
inline int prefix(const T *first, const T *second, int limit) {
	if (!limit) return 0;
	int matched = 0;
	if constexpr (std::is_integral_v<T> && std::has_unique_object_representations_v<T>) {
		const auto *a = reinterpret_cast<const unsigned char *>(first);
		const auto *b = reinterpret_cast<const unsigned char *>(second);
		std::size_t offset = 0, size = std::size_t(limit) * sizeof(T);
		while (size - offset >= 8) {
			std::uint64_t x, y;
			std::memcpy(&x, a + offset, 8);
			std::memcpy(&y, b + offset, 8);
			auto difference = x ^ y;
			if (difference) {
				int bits = std::endian::native == std::endian::little ? std::countr_zero(difference) : std::countl_zero(difference);
				return static_cast<int>((offset + bits / 8) / sizeof(T));
			}
			offset += 8;
#if defined(__x86_64__)
			if constexpr (Vectorize) if (size - offset >= 64 && has_avx2())
				return static_cast<int>((offset + forward_avx2(a + offset, b + offset, size - offset)) / sizeof(T));
#endif
		}
		matched = static_cast<int>(offset / sizeof(T));
	}
	while (matched < limit && first[matched] == second[matched]) ++matched;
	return matched;
}

template<bool Vectorize = true, class T>
inline int suffix(const T *first_end, const T *second_end, int limit) {
	if (!limit) return 0;
	int matched = 0;
	if constexpr (std::is_integral_v<T> && std::has_unique_object_representations_v<T>) {
		const auto *a = reinterpret_cast<const unsigned char *>(first_end);
		const auto *b = reinterpret_cast<const unsigned char *>(second_end);
		std::size_t offset = 0, size = std::size_t(limit) * sizeof(T);
		while (size - offset >= 8) {
			std::uint64_t x, y;
			std::memcpy(&x, a - offset - 8, 8);
			std::memcpy(&y, b - offset - 8, 8);
			auto difference = x ^ y;
			if (difference) {
				int bits = std::endian::native == std::endian::little ? std::countl_zero(difference) : std::countr_zero(difference);
				return static_cast<int>((offset + bits / 8) / sizeof(T));
			}
			offset += 8;
#if defined(__x86_64__)
			if constexpr (Vectorize) if (size - offset >= 64 && has_avx2())
				return static_cast<int>((offset + backward_avx2(a - offset, b - offset, size - offset)) / sizeof(T));
#endif
		}
		matched = static_cast<int>(offset / sizeof(T));
	}
	while (matched < limit && first_end[-matched - 1] == second_end[-matched - 1]) ++matched;
	return matched;
}
}


#line 1 "components/sequence_view.hpp"



#line 5 "components/sequence_view.hpp"
#include <functional>
#line 10 "components/sequence_view.hpp"

namespace sequence_view_detail {
template<class R>
concept CharSequence = requires(const R &s) { std::span<const char>(s); } && !std::is_convertible_v<const R &, std::string_view>;

inline std::string_view char_view(std::string_view s) { return s; }

template<CharSequence R>
std::string_view char_view(const R &s) {
	std::span<const char> view(s);
	return {view.data(), view.size()};
}

template<class View, class Push>
void append_with_prefix(View s, const std::vector<int> &prefix, Push push) {
	if constexpr (std::is_same_v<typename View::value_type, int>) {
		std::less<const int *> less;
		if (!s.empty() && !prefix.empty() && !less(s.data(), prefix.data()) && less(s.data(), prefix.data() + prefix.size())) {
			std::size_t start = s.data() - prefix.data(), end = start + s.size();
			for (std::size_t i = start; i < end; ++i) push(prefix[i]);
			return;
		}
	}
	for (auto c : s) push(c);
}
}


#line 1 "components/static_range_min.hpp"



#line 1 "components/default_init_allocator.hpp"



#include <memory>
#include <new>

template <class T>
struct DefaultInitAllocator : std::allocator<T> {
	template <class U>
	struct rebind {
		using other = DefaultInitAllocator<U>;
	};
	DefaultInitAllocator() = default;
	template <class U>
	DefaultInitAllocator(const DefaultInitAllocator<U> &) noexcept {}
	template <class U>
	void construct(U *p) { ::new (static_cast<void *>(p)) U; }
};


#line 1 "data_structure/sparse_table.hpp"



#line 14 "data_structure/sparse_table.hpp"

template <class S, auto op, auto e = nullptr>
class SparseTable {
	using Value = std::conditional_t<std::is_same_v<S, bool>, std::uint8_t, S>;
	using Reference = std::conditional_t<std::is_same_v<S, bool>, bool, const S &>;
	int n = 0;
	std::vector<std::vector<Value, DefaultInitAllocator<Value>>> data;
	static decltype(auto) combine(const Value &a, const Value &b) {
		if constexpr (std::is_same_v<S, bool> || !std::is_invocable_v<decltype(op), const S &, const S &>) return S(op(S(a), S(b)));
		else return op(a, b);
	}

  public:
	SparseTable() = default;
	SparseTable(const SparseTable &) = default;
	SparseTable &operator=(const SparseTable &) = default;
	SparseTable(SparseTable &&other) noexcept : n(std::exchange(other.n, 0)), data(std::move(other.data)) {}
	SparseTable &operator=(SparseTable &&other) noexcept {
		if (this != &other) {
			n = std::exchange(other.n, 0);
			data = std::move(other.data);
		}
		return *this;
	}
	explicit SparseTable(const std::vector<S> &a) { build(a); }
	void clear() {
		data.clear();
		n = 0;
	}
	void build(const std::vector<S> &a) {
		assert(a.size() <= std::size_t(std::numeric_limits<int>::max()));
		build(static_cast<int>(a.size()), [&](int i) -> S { return a[i]; });
	}
	template <class F>
	void build(int size, F value) {
		assert(size >= 0);
		n = size;
		data.resize(std::bit_width(unsigned(n)));
		if (!n) return;
		if constexpr (std::is_default_constructible_v<Value>) {
			data[0].resize(n);
			for (int i = 0; i < n; ++i) data[0][i] = value(i);
		} else {
			data[0].clear();
			data[0].reserve(n);
			for (int i = 0; i < n; ++i) data[0].push_back(value(i));
		}
		for (int k = 1; k < std::bit_width(unsigned(n)); ++k) {
			int length = n - (1U << k) + 1, half = 1U << (k - 1);
			if constexpr (std::is_default_constructible_v<Value>) {
				data[k].resize(length);
				for (int i = 0; i < length; ++i) data[k][i] = combine(data[k - 1][i], data[k - 1][i + half]);
			} else {
				data[k].clear();
				data[k].reserve(length);
				for (int i = 0; i < length; ++i) data[k].push_back(combine(data[k - 1][i], data[k - 1][i + half]));
			}
		}
	}
	int size() const { return n; }
	bool empty() const { return n == 0; }
	Reference operator[](int i) const {
		assert(0 <= i && i < n);
		return data[0][i];
	}
	S prod(int l, int r) const {
		assert(0 <= l && l <= r && r <= n);
		if constexpr (std::is_same_v<decltype(e), std::nullptr_t>) assert(l < r);
		else if (l == r) return e();
		return prod_unchecked(l, r);
	}
	S prod_unchecked(int l, int r) const {
		int k = std::bit_width(unsigned(r - l)) - 1;
		return combine(data[k][l], data[k][r - (1U << k)]);
	}
	S all_prod() const { return prod(0, n); }
};


#line 16 "components/static_range_min.hpp"

template <class T = int, bool FastBoundaries = false> class StaticRangeMin {
	static T minimum(T a, T b) { return b < a ? b : a; }
	std::vector<T> values_;
	std::vector<std::uint32_t, DefaultInitAllocator<std::uint32_t>> masks_;
	SparseTable<T, minimum> blocks_;
	int block_shift_ = 0;
	static constexpr bool fast = FastBoundaries && std::is_integral_v<T> && !std::is_same_v<T, bool>;
	struct Boundaries {
		using Buffer = std::conditional_t<fast, std::vector<T, DefaultInitAllocator<T>>, std::vector<T>>;
		Buffer prefix, suffix;
	};
	struct Empty {};
	[[no_unique_address]] std::conditional_t<FastBoundaries, Boundaries, Empty> boundaries_;
	T within(int first, int l, int r) const {
		auto mask = masks_[r - 1] & (~std::uint32_t(0) << (l - first));
		return values_[first + std::countr_zero(mask)];
	}

  public:
	StaticRangeMin() = default;
	explicit StaticRangeMin(std::vector<T> values) { build(std::move(values)); }
	void build(std::vector<T> values) {
		assert(values.size() <= std::size_t(std::numeric_limits<int>::max()));
		values_ = std::move(values);
		int n = size();
		const int width = int(std::bit_ceil(unsigned(std::bit_width(unsigned(n)))));
		block_shift_ = std::countr_zero(unsigned(width));
		masks_.resize(n);
		if constexpr (fast) {
			boundaries_.prefix.resize(n);
			boundaries_.suffix.resize(n);
		} else if constexpr (FastBoundaries) {
			boundaries_.prefix = values_;
			boundaries_.suffix = values_;
		}
		for (int first = 0; first < n;) {
			int last = first + std::min(width, n - first);
			std::uint32_t mask = 0;
			for (int i = first; i < last; ++i) {
				while (mask && !(values_[first + std::bit_width(mask) - 1] < values_[i]))
					mask &= ~(std::uint32_t(1) << (std::bit_width(mask) - 1));
				mask |= std::uint32_t(1) << (i - first);
				masks_[i] = mask;
				if constexpr (fast)
					boundaries_.prefix[i] = values_[first + std::countr_zero(mask)];
			}
			if constexpr (FastBoundaries) {
				if constexpr (fast) boundaries_.suffix[last - 1] = values_[last - 1];
				else for (int i = first + 1; i < last; ++i) boundaries_.prefix[i] = minimum(boundaries_.prefix[i - 1], values_[i]);
				for (int i = last - 1; i > first; --i) boundaries_.suffix[i - 1] = minimum(values_[i - 1], boundaries_.suffix[i]);
			}
			first = last;
		}
		blocks_.build(n ? ((n - 1) >> block_shift_) + 1 : 0, [&](int i) {
			int first = i << block_shift_;
			int last = first + std::min(width, n - first);
			if constexpr (FastBoundaries) return T(boundaries_.prefix[last - 1]);
			else return within(first, first, last);
		});
	}
	int size() const { return static_cast<int>(values_.size()); }
	bool empty() const { return values_.empty(); }
	std::conditional_t<std::is_same_v<T, bool>, bool, const T &> operator[](int i) const {
		assert(0 <= i && i < size());
		return values_[i];
	}
	T prod(int l, int r) const {
		assert(0 <= l && l < r && r <= size());
		int a = l >> block_shift_, b = (r - 1) >> block_shift_;
		if (a == b) return within(a << block_shift_, l, r);
		T value = [&] {
			if constexpr (FastBoundaries) return minimum(boundaries_.suffix[l], boundaries_.prefix[r - 1]);
			else {
				int right = b << block_shift_;
				return minimum(within(a << block_shift_, l, (a + 1) << block_shift_), within(right, right, r));
			}
		}();
		if (a + 1 < b) value = minimum(value, blocks_.prod_unchecked(a + 1, b));
		return value;
	}
	std::vector<T> prod_many(std::span<const std::pair<int, int>> ranges) const {
		std::vector<T> result;
		result.reserve(ranges.size());
		if constexpr (FastBoundaries) {
			for (auto [l, r] : ranges) result.emplace_back(prod(l, r));
		} else {
			std::array<int, 32> left, right;
			const int shift = block_shift_, offset_mask = (1 << shift) - 1;
			for (std::size_t first = 0; first < ranges.size(); first += 32) {
				int count = int(std::min<std::size_t>(32, ranges.size() - first));
				auto [sample_l, sample_r] = ranges[first];
				assert(0 <= sample_l && sample_l < sample_r && sample_r <= size());
				bool wide = std::is_integral_v<T> && sample_r - sample_l >= 256;
				if (wide) {
					int a = sample_l >> shift, b = (sample_r - 1) >> shift;
					T middle = blocks_.prod_unchecked(a + 1, b);
					wide = !(blocks_[a] < middle) && !(blocks_[b] < middle);
				}
				for (int i = 1; i < count && wide; ++i) wide = ranges[first + i].second - ranges[first + i].first >= 256;
				if (wide) {
					for (int i = 0; i < count; ++i) {
						auto [l, r] = ranges[first + i];
						assert(0 <= l && l < r && r <= size());
						int a = l >> shift, b = (r - 1) >> shift;
						T value = blocks_.prod_unchecked(a + 1, b);
						if (blocks_[a] < value) value = minimum(value, within(a << shift, l, (a + 1) << shift));
						if (blocks_[b] < value) value = minimum(value, within(b << shift, b << shift, r));
						result.emplace_back(std::move(value));
					}
					continue;
				}
				for (int i = 0; i < count; ++i) {
					auto [l, r] = ranges[first + i];
					assert(0 <= l && l < r && r <= size());
					int a = l & ~offset_mask, b = (r - 1) & ~offset_mask;
					auto mask = masks_[a == b ? r - 1 : a + offset_mask] & (~std::uint32_t(0) << (l - a));
					left[i] = a + std::countr_zero(mask);
					right[i] = a == b ? left[i] : b + std::countr_zero(masks_[r - 1]);
#if defined(__GNUC__) || defined(__clang__)
					if constexpr (!std::is_same_v<T, bool>) {
						__builtin_prefetch(values_.data() + left[i]);
						__builtin_prefetch(values_.data() + right[i]);
					}
#endif
				}
				for (int i = 0; i < count; ++i) {
					auto [l, r] = ranges[first + i];
					T value = minimum(values_[left[i]], values_[right[i]]);
					int a = (l >> shift) + 1, b = (r - 1) >> shift;
					if (a < b) value = minimum(value, blocks_.prod_unchecked(a, b));
					result.emplace_back(std::move(value));
				}
			}
		}
		return result;
	}

	T all_prod() const { return prod(0, size()); }
};


#line 10 "string/suffix_tree.hpp"
#include <optional>
#line 12 "string/suffix_tree.hpp"
#include <string>
#line 14 "string/suffix_tree.hpp"

namespace suffix_tree_detail {
struct Locus { int node, length; };
}

template <class Symbol>
class BasicSuffixTree {
	static_assert(std::is_integral_v<Symbol> && !std::is_same_v<Symbol, bool> && sizeof(Symbol) <= 8 && std::is_same_v<Symbol, std::remove_cv_t<Symbol>>);
	static constexpr bool bytes = std::is_same_v<Symbol, char>;
	using Storage = std::conditional_t<bytes, std::string, std::vector<Symbol>>;
	using View = std::conditional_t<bytes, std::string_view, std::span<const Symbol>>;
	using Key = std::conditional_t<bytes, unsigned char, Symbol>;
	static Key key(Symbol value) { return static_cast<Key>(value); }
	struct Node { int parent, depth, left, right; };
	Storage text_;
	mutable std::vector<Node> nodes_;
	std::vector<int> sa_;
	mutable std::vector<int> lcp_, rank_;
	mutable std::vector<int> terminals_, branches_, offset_, children_;
	mutable std::vector<Key> symbols_;
	mutable std::array<int, bytes ? 256 : 0> root_children_{};
	mutable bool lcp_ready_ = false, tree_ready_ = false;
	mutable std::uint64_t distinct_ = 0;
	mutable std::optional<StaticRangeMin<std::uint64_t>> index_;
	void check([[maybe_unused]] int v) const { prepare_tree(); assert(0 <= v && v < static_cast<int>(nodes_.size())); }
	int range_end(int v) const { int r = nodes_[v].right; return r < 0 ? nodes_[-r - 1].right : r; }
	void prepare_lcp() const {
		if (lcp_ready_) return;
		int n = size();
		rank_.resize(n + 1);
		for (int i = 0; i <= n; ++i) rank_[sa_[i]] = i;
		lcp_.assign(n, 0);
		for (int p = 0, h = 0; p < n; ++p) {
			if (h) --h;
			int i = rank_[p], q = sa_[i - 1];
			h += sequence_compare_detail::prefix(text_.data() + p + h, text_.data() + q + h, std::min(n - p, n - q) - h);
			lcp_[i - 1] = h;
		}
		distinct_ = std::uint64_t(n) * (n + 1) / 2;
		for (int value : lcp_) distinct_ -= value;
		lcp_ready_ = true;
	}
	void prepare_tree() const {
		if (tree_ready_) return;
		prepare_lcp();
		int n = size();
		nodes_.clear();
		nodes_.reserve(std::size_t(n) + 1);
		nodes_.push_back({-1, 0, 0, n + 1});
		terminals_.assign(n + 1, 0);
		branches_.resize(n);
		std::vector<int> stack{0};
		for (int i = 1; i <= n; ++i) {
			int common = lcp_[i - 1], last = -1;
			while (nodes_[stack.back()].depth > common) { last = stack.back(); nodes_[last].right = i; stack.pop_back(); }
			if (nodes_[stack.back()].depth < common) {
				int v = static_cast<int>(nodes_.size());
				nodes_.push_back({stack.back(), common, nodes_[last].left, n + 1});
				nodes_[last].parent = v;
				stack.push_back(v);
			}
			branches_[i - 1] = stack.back();
			int v = static_cast<int>(nodes_.size()), p = sa_[i];
			nodes_.push_back({stack.back(), n - p, i, n + 1});
			terminals_[p] = v;
			stack.push_back(v);
		}
		int count = static_cast<int>(nodes_.size());
		offset_.assign(nodes_.size() + 1, 0);
		for (int v = 1; v < count; ++v) ++offset_[nodes_[v].parent + 1];
		for (int v = 0; v < count; ++v) offset_[v + 1] += offset_[v];
		children_.resize(nodes_.size() - 1);
		symbols_.resize(children_.size());
		auto cursor = offset_;
		for (int v = 1; v < count; ++v) {
			int p = nodes_[v].parent, i = cursor[p]++;
			children_[i] = v;
			symbols_[i] = key(text_[sa_[nodes_[v].left] + nodes_[p].depth]);
		}
		if constexpr (bytes) {
			root_children_.fill(-1);
			for (int i = offset_[0]; i < offset_[1]; ++i) {
				int v = children_[i];
				root_children_[key(text_[sa_[nodes_[v].left]])] = v;
			}
		}
		for (int i = n; i >= 0; --i) {
			int v = terminals_[sa_[i]];
			if (offset_[v + 1] - offset_[v] == 1) {
				int u = children_[offset_[v]];
				nodes_[v].right = nodes_[u].right < 0 ? nodes_[u].right : -u - 1;
			}
		}
		tree_ready_ = true;
	}
	void prepare_index() const {
		prepare_tree();
		if (index_) return;
		std::vector<std::uint64_t> values(size());
		for (int i = 0; i < size(); ++i) values[i] = (std::uint64_t(lcp_[i]) << 32) | std::uint32_t(branches_[i]);
		index_.emplace(std::move(values));
	}
	int child(int v, Key c) const {
		if constexpr (bytes) if (!v) return root_children_[c];
		int l = offset_[v], r = offset_[v + 1];
		if (r - l <= 4) {
			for (int i = l; i < r; ++i) if (symbols_[i] == c) return children_[i];
			return -1;
		}
		int end = r;
		while (l < r) { int m = l + (r - l) / 2; if (symbols_[m] < c) l = m + 1; else r = m; }
		return l < end && symbols_[l] == c ? children_[l] : -1;
	}

  public:
	using Locus = suffix_tree_detail::Locus;
	static constexpr int root = 0;
	BasicSuffixTree() { build({}); }
	explicit BasicSuffixTree(View s) { build(s); }
	template <sequence_view_detail::CharSequence R> requires bytes
	explicit BasicSuffixTree(const R &s) : BasicSuffixTree(sequence_view_detail::char_view(s)) {}
	BasicSuffixTree(const BasicSuffixTree &) = default;
	BasicSuffixTree &operator=(const BasicSuffixTree &) = default;
	BasicSuffixTree(BasicSuffixTree &&other) : BasicSuffixTree() { swap(other); }
	BasicSuffixTree &operator=(BasicSuffixTree &&other) {
		if (this != &other) { BasicSuffixTree moved(std::move(other)); swap(moved); }
		return *this;
	}
	void swap(BasicSuffixTree &other) noexcept {
		text_.swap(other.text_);
		nodes_.swap(other.nodes_);
		sa_.swap(other.sa_); lcp_.swap(other.lcp_); rank_.swap(other.rank_);
		terminals_.swap(other.terminals_); branches_.swap(other.branches_);
		offset_.swap(other.offset_); children_.swap(other.children_);
		symbols_.swap(other.symbols_);
		root_children_.swap(other.root_children_);
		std::swap(distinct_, other.distinct_);
		std::swap(lcp_ready_, other.lcp_ready_);
		std::swap(tree_ready_, other.tree_ready_);
		index_.swap(other.index_);
	}
	void build(View s) {
		assert(s.size() < std::size_t(std::numeric_limits<int>::max() / 2));
		Storage copy = [&] {
			if constexpr (bytes) return Storage(s);
			else return Storage(s.begin(), s.end());
		}();
		text_.swap(copy);
		int n = size();
		if constexpr (bytes) sa_ = suffix_array_detail::bytes(text_);
		else sa_ = ::suffix_array(text_);
		sa_.insert(sa_.begin(), n);
		rank_.clear(); lcp_.clear();
		lcp_ready_ = false;
		nodes_.clear(); terminals_.clear(); branches_.clear(); offset_.clear(); children_.clear(); symbols_.clear();
		tree_ready_ = false;
		index_.reset();
		prepare_tree();
	}
	template <sequence_view_detail::CharSequence R> requires bytes
	void build(const R &s) { build(sequence_view_detail::char_view(s)); }
	void clear() { build({}); }
	int size() const { return static_cast<int>(text_.size()); }
	bool empty() const { return text_.empty(); }
	int node_count() const { prepare_tree(); return static_cast<int>(nodes_.size()); }
	View text() const { return {text_.data(), text_.size()}; }
	int parent(int v) const { check(v); return nodes_[v].parent; }
	int depth(int v) const { check(v); return nodes_[v].depth; }
	std::pair<int, int> edge_range(int v) const {
		check(v);
		if (!v) return {0, 0};
		int p = sa_[nodes_[v].left];
		return {p + nodes_[nodes_[v].parent].depth, p + nodes_[v].depth};
	}
	std::pair<int, int> label_range(int v) const { check(v); int p = sa_[nodes_[v].left]; return {p, p + nodes_[v].depth}; }
	std::span<const int> children(int v) const {
		check(v);
		int count = offset_[v + 1] - offset_[v];
		return count ? std::span<const int>(children_.data() + offset_[v], count) : std::span<const int>{};
	}
	int transition(int v, Symbol c) const { check(v); return child(v, key(c)); }
	int suffix_start(int v) const { check(v); int p = sa_[nodes_[v].left]; return size() - p == nodes_[v].depth ? p : -1; }
	int suffix_node(int p) const { prepare_tree(); assert(0 <= p && p <= size()); return terminals_[p]; }
	std::pair<int, int> occurrence_range(int v) const { check(v); return {nodes_[v].left, range_end(v)}; }
	int occurrence_count(int v) const { check(v); return range_end(v) - nodes_[v].left; }
	const std::vector<int> &suffix_array() const { return sa_; }
	const std::vector<int> &lcp_array() const { prepare_lcp(); return lcp_; }
	std::uint64_t distinct_substrings() const { prepare_lcp(); return distinct_; }
	std::optional<Locus> find(View pattern) const {
		prepare_tree();
		if (pattern.size() > text_.size()) return std::nullopt;
		int v = 0, matched = 0, length = static_cast<int>(pattern.size());
		while (matched < length) {
			int u = child(v, key(pattern[matched]));
			if (u == -1) return std::nullopt;
			if (nodes_[u].right >= 0) {
				int start = sa_[nodes_[u].left] + matched;
				int take = std::min(length - matched, nodes_[u].depth - matched);
				if (sequence_compare_detail::prefix(text_.data() + start, pattern.data() + matched, take) != take) return std::nullopt;
				matched += take;
				v = u;
				continue;
			}
			int end = -nodes_[u].right - 1;
			int start = sa_[nodes_[end].left] + nodes_[v].depth;
			int take = std::min(length - matched, nodes_[end].depth - nodes_[v].depth);
			if (sequence_compare_detail::prefix(text_.data() + start, pattern.data() + matched, take) != take) return std::nullopt;
			matched += take;
			if (matched < nodes_[end].depth && nodes_[u].depth < matched) {
				int l = nodes_[u].left + 1, r = std::min(nodes_[end].left, nodes_[u].left + matched - nodes_[u].depth);
				while (l < r) { int m = l + (r - l) / 2; if (size() - sa_[m] < matched) l = m + 1; else r = m; }
				v = l == nodes_[end].left ? end : terminals_[sa_[l]];
			} else v = matched <= nodes_[u].depth ? u : end;
		}
		return Locus{v, length};
	}
	template <sequence_view_detail::CharSequence R> requires bytes
	std::optional<Locus> find(const R &pattern) const { return find(sequence_view_detail::char_view(pattern)); }
	std::optional<Locus> advance(Locus locus, Symbol c) const {
		check(locus.node);
		int v = locus.node;
		assert((!v && locus.length == 0) || (v && nodes_[nodes_[v].parent].depth < locus.length && locus.length <= nodes_[v].depth));
		if (locus.length < nodes_[v].depth) {
			if (text_[sa_[nodes_[v].left] + locus.length] != c) return std::nullopt;
			return Locus{v, locus.length + 1};
		}
		int u = child(v, key(c));
		return u == -1 ? std::nullopt : std::optional<Locus>(Locus{u, locus.length + 1});
	}
	bool contains(View pattern) const { return find(pattern).has_value(); }
	int count(View pattern) const { auto locus = find(pattern); return locus ? occurrence_count(locus->node) : 0; }
	std::vector<int> occurrences(View pattern) const {
		auto locus = find(pattern);
		if (!locus) return {};
		auto [l, r] = occurrence_range(locus->node);
		return {sa_.begin() + l, sa_.begin() + r};
	}
	template <sequence_view_detail::CharSequence R> requires bytes
	bool contains(const R &pattern) const { return contains(sequence_view_detail::char_view(pattern)); }
	template <sequence_view_detail::CharSequence R> requires bytes
	int count(const R &pattern) const { return count(sequence_view_detail::char_view(pattern)); }
	template <sequence_view_detail::CharSequence R> requires bytes
	std::vector<int> occurrences(const R &pattern) const { return occurrences(sequence_view_detail::char_view(pattern)); }
	int lcp(int p, int q) const {
		assert(0 <= p && p <= size() && 0 <= q && q <= size());
		if (p == q) return size() - p;
		prepare_lcp();
		int a = rank_[p], b = rank_[q];
		if (a > b) std::swap(a, b);
		prepare_index();
		return static_cast<int>(index_->prod(a, b) >> 32);
	}
	int lca(int u, int v) const {
		check(u); check(v);
		int end_u = range_end(u), end_v = range_end(v);
		if (nodes_[u].left <= nodes_[v].left && end_v <= end_u) return u;
		if (nodes_[v].left <= nodes_[u].left && end_u <= end_v) return v;
		int a = nodes_[u].left, b = nodes_[v].left;
		if (a > b) std::swap(a, b);
		prepare_index();
		return static_cast<int>(index_->prod(a, b) & 0xffffffffu);
	}
	int suffix_link(int v) const {
		check(v);
		if (!v) return 0;
		int p = suffix_start(v);
		if (p >= 0) return terminals_[p + 1];
		return lca(terminals_[sa_[nodes_[v].left] + 1], terminals_[sa_[range_end(v) - 1] + 1]);
	}
};

using SuffixTree = BasicSuffixTree<char>;


#line 1 "components/fast_io.hpp"



#line 8 "components/fast_io.hpp"
#include <charconv>
#line 11 "components/fast_io.hpp"
#include <cstdio>
#line 14 "components/fast_io.hpp"
#include <stdexcept>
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


#line 4 "test/suffix_tree_array.test.cpp"

int main() {
	FastInput in;
	FastOutput out;
	std::string s;
	in.read(s);
	SuffixTree tree(s);
	const auto &sa = tree.suffix_array();
	for (int i = 1; i <= tree.size(); ++i) { if (i != 1) out.write(' '); out.write(sa[i]); }
	out.write('\n');
}
