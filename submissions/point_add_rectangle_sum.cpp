#line 1 "test/weighted_wavelet_matrix_rectangle.test.cpp"
#define PROBLEM "https://judge.yosupo.jp/problem/point_add_rectangle_sum"
#line 1 "data_structure/weighted_wavelet_matrix.hpp"



#line 1 "components/wavelet_compression.hpp"



#include <algorithm>
#include <array>
#include <bit>
#line 1 "components/assert.hpp"



#include <cassert>
#ifndef assert
// oj-bundle may omit a repeated <cassert>.
#include <assert.h>
#endif


#line 8 "components/wavelet_compression.hpp"
#include <cstdint>
#include <limits>
#include <map>
#include <type_traits>
#include <utility>
#include <vector>

namespace wavelet_detail {
template<class T>
bool equivalent(const T &a, const T &b) {
	if constexpr (std::is_integral_v<T>) return a == b;
	else return !(a < b) && !(b < a);
}

template<class T>
std::uint32_t lower_code(const std::vector<T> &values, bool dense, const T &x) {
	if (values.empty()) return 0;
	if constexpr (std::is_integral_v<T> && sizeof(T) <= 8)
		if (dense) {
			if (x <= values.front()) return 0;
			if (values.back() < x) return static_cast<int>(values.size());
			return std::uint64_t(x) - std::uint64_t(values.front());
		}
	int p = 0, length = static_cast<int>(values.size());
	while (length > 1) {
		int half = length / 2;
		p += (values[p + half] < x) * half;
		length -= half;
	}
	return p + (values[p] < x);
}

template<class T, bool WithPositions = true>
std::vector<std::uint32_t> compress(const std::vector<T> &a, std::vector<T> &values,
	int &ordered, std::vector<int> &positions, std::vector<int> &offsets) {
	assert(a.size() <= std::size_t(std::numeric_limits<int>::max()));
	const int n = static_cast<int>(a.size());
	ordered = 0;
	if constexpr (WithPositions) offsets.clear();
	std::vector<std::uint32_t> current(n);
	bool ascending = std::is_sorted(a.begin(), a.end());
	if (ascending || std::is_sorted(a.rbegin(), a.rend())) {
		ordered = ascending ? 1 : -1;
		values.clear();
		values.reserve(n);
		for (int i = 0; i < n; ++i) {
			int j = ascending ? i : n - 1 - i;
			if (values.empty() || values.back() != a[j]) values.push_back(a[j]);
			current[j] = static_cast<int>(values.size()) - 1;
		}
		if (values.capacity() > 2 * values.size()) values.shrink_to_fit();
		if constexpr (WithPositions) positions.clear();
		return current;
	}
	if constexpr (std::is_integral_v<T> && !std::is_same_v<T, bool> && sizeof(T) <= 8) {
		if (n >= 1024) {
			using U = std::make_unsigned_t<T>;
			struct [[gnu::packed]] Item {
				U key;
				std::uint32_t index;
			};
			std::vector<Item> order(n);
			U lo = std::numeric_limits<U>::max(), hi = 0;
			constexpr U sign = std::is_signed_v<T> ? U(1) << (sizeof(T) * 8 - 1) : U(0);
			for (int i = 0; i < n; ++i) {
				U key = U(a[i]) ^ sign;
				order[i] = {key, std::uint32_t(i)};
				lo = std::min(lo, key);
				hi = std::max(hi, key);
			}
			if (hi - lo < 65536 && std::uint64_t(hi - lo) < unsigned(n)) {
				std::vector<int> codes(std::size_t(hi - lo) + 1, -1);
				for (const auto &v : order) codes[v.key - lo] = 0;
				values.clear();
				values.reserve(codes.size());
				for (std::size_t i = 0; i < codes.size(); ++i)
					if (codes[i] == 0) {
						codes[i] = static_cast<int>(values.size());
						values.push_back(T(U(lo + U(i)) ^ sign));
					}
				for (const auto &v : order) current[v.index] = codes[v.key - lo];
				if (values.capacity() > 2 * values.size()) values.shrink_to_fit();
				if constexpr (WithPositions) positions.clear();
				return current;
			}
			std::vector<Item> next(n);
			int width = std::bit_width(U(lo ^ hi)), span_width = std::bit_width(U(hi - lo));
			if ((width + 10) / 11 > (span_width + 10) / 11) {
				for (auto &v : order) v.key -= lo;
				width = span_width;
			}
			for (int shift = 0; shift < width; shift += 11) {
				std::array<int, 2048> offsets{};
				for (const auto &v : order) ++offsets[(v.key >> shift) & 2047];
				int total = 0;
				for (int &c : offsets) {
					int t = c;
					c = total;
					total += t;
				}
				for (const auto &v : order) next[offsets[(v.key >> shift) & 2047]++] = v;
				order.swap(next);
			}
			values.clear();
			values.reserve(n);
			U previous = 0;
			if constexpr (WithPositions) {
				positions.resize(n);
				offsets.reserve(std::size_t(n) + 1);
			}
			for (int j = 0; j < n; ++j) {
				const auto &v = order[j];
				if (values.empty() || v.key != previous) {
					values.push_back(a[v.index]);
					if constexpr (WithPositions) offsets.push_back(j);
				}
				previous = v.key;
				current[v.index] = static_cast<int>(values.size()) - 1;
				if constexpr (WithPositions) positions[j] = v.index;
			}
			if constexpr (WithPositions) offsets.push_back(n);
			if (values.capacity() > 2 * values.size()) values.shrink_to_fit();
			return current;
		}
	}
	values = a;
	std::sort(values.begin(), values.end());
	values.erase(std::unique(values.begin(), values.end()), values.end());
	if (values.capacity() > 2 * values.size()) values.shrink_to_fit();
	for (int i = 0; i < n; ++i) current[i] = lower_code<T>(values, false, a[i]);
	if constexpr (WithPositions) positions.clear();
	return current;
}

template<class T> struct ValueIndex {
	int n = 0;
	std::vector<T> values;
	std::vector<std::uint32_t> original;
	void build(const std::vector<T> &a) {
		assert(a.size() <= std::size_t(std::numeric_limits<int>::max()));
		n = static_cast<int>(a.size());
		if constexpr (std::is_integral_v<T> && !std::is_same_v<T, bool> && sizeof(T) <= 8) {
			int ordered = 0;
			std::vector<int> positions, offsets;
			original = compress<T, false>(a, values, ordered, positions, offsets);
		} else {
			std::map<T, std::uint32_t> codes;
			for (const T &x : a) codes.try_emplace(x, 0);
			std::vector<T> sorted;
			sorted.reserve(codes.size());
			for (auto &[x, code] : codes) {
				code = static_cast<std::uint32_t>(sorted.size());
				sorted.push_back(x);
			}
			std::vector<std::uint32_t> ranks(n);
			for (int i = 0; i < n; ++i) ranks[i] = codes.find(a[i])->second;
			values = std::move(sorted);
			original = std::move(ranks);
		}
	}
	std::uint32_t code(const T &x) const { return lower_code(values, false, x); }
};
}


#line 1 "components/quad_bit_vector.hpp"



#line 8 "components/quad_bit_vector.hpp"
#include <cstddef>
#line 11 "components/quad_bit_vector.hpp"
#if defined(__x86_64__) || defined(__i386__)
#include <immintrin.h>
#endif

struct QuadBitVector {
	struct Block {
		std::uint64_t low = 0, high = 0;
		std::array<int, 4> prefix{};
	};
	int n;
	std::vector<Block> blocks;

#if defined(__x86_64__) || defined(__i386__)
	__attribute__((target("avx2"))) static void pack_avx2(const std::uint32_t *a, int n, int shift, Block *blocks) {
		auto low_shift = _mm_cvtsi32_si128(31 - shift), high_shift = _mm_cvtsi32_si128(30 - shift);
		for (int w = 0; w < (n >> 6) + bool(n & 63); ++w) {
			int start = w * 64;
			std::uint64_t low = 0, high = 0;
			int length = std::min(64, n - start), j = 0;
			for (; j + 8 <= length; j += 8) {
				auto x = _mm256_loadu_si256(reinterpret_cast<const __m256i *>(a + start + j));
				low |= std::uint64_t(_mm256_movemask_ps(_mm256_castsi256_ps(_mm256_sll_epi32(x, low_shift)))) << j;
				high |= std::uint64_t(_mm256_movemask_ps(_mm256_castsi256_ps(_mm256_sll_epi32(x, high_shift)))) << j;
			}
			for (; j < length; ++j) {
				low |= std::uint64_t((a[start + j] >> shift) & 1) << j;
				high |= std::uint64_t((a[start + j] >> (shift + 1)) & 1) << j;
			}
			blocks[w].low = low;
			blocks[w].high = high;
		}
		blocks[n >> 6].low = n & 63 ? blocks[n >> 6].low : 0;
		blocks[n >> 6].high = n & 63 ? blocks[n >> 6].high : 0;
	}
#endif
	explicit QuadBitVector(int n = 0) : n(n), blocks((n >> 6) + 1) {}
	void build(const std::vector<std::uint32_t> &a, int shift) {
		assert(a.size() == std::size_t(n) && 0 <= shift && shift <= 30);
		[[maybe_unused]] bool vectorized = false;
#if defined(__x86_64__) || defined(__i386__)
		vectorized = n >= 64 && __builtin_cpu_supports("avx2");
		if (vectorized) pack_avx2(a.data(), n, shift, blocks.data());
#endif
		std::array<int, 4> counts{};
		for (int w = 0; w < static_cast<int>(blocks.size()); ++w) {
			std::uint64_t low = 0, high = 0;
			int start = w * 64, length = std::min(64, n - start);
			if (vectorized) low = blocks[w].low, high = blocks[w].high;
			else
				for (int j = 0; j < length; ++j) {
					low |= std::uint64_t((a[start + j] >> shift) & 1) << j;
					high |= std::uint64_t((a[start + j] >> (shift + 1)) & 1) << j;
				}
			blocks[w] = {low, high, counts};
			int c1 = std::popcount(low & ~high), c2 = std::popcount(~low & high), c3 = std::popcount(low & high);
			counts[0] += length - c1 - c2 - c3;
			counts[1] += c1;
			counts[2] += c2;
			counts[3] += c3;
		}
	}
	std::uint64_t mask(const Block &b, int digit) const {
		return ((digit & 1) ? b.low : ~b.low) & ((digit & 2) ? b.high : ~b.high);
	}

	int rank(int r, int digit) const {
		const auto &b = blocks[r >> 6];
		return b.prefix[digit] + std::popcount(mask(b, digit) & ((std::uint64_t(1) << (r & 63)) - 1));
	}
	int below(int r, int digit) const {
		if (!digit) return 0;
		if (digit == 1) return rank(r, 0);
		if (digit == 3) return r - rank(r, 3);
		const auto &b = blocks[r >> 6];
		return b.prefix[0] + b.prefix[1] + std::popcount(~b.high & ((std::uint64_t(1) << (r & 63)) - 1));
	}
	std::array<int, 4> ranks(int r) const {
		const auto &b = blocks[r >> 6];
		std::uint64_t m = (std::uint64_t(1) << (r & 63)) - 1;
		std::array<int, 4> a;
		a[1] = b.prefix[1] + std::popcount(b.low & ~b.high & m);
		a[2] = b.prefix[2] + std::popcount(~b.low & b.high & m);
		a[3] = b.prefix[3] + std::popcount(b.low & b.high & m);
		a[0] = r - a[1] - a[2] - a[3];
		return a;
	}
};


#line 1 "components/fenwick_sum.hpp"



#line 10 "components/fenwick_sum.hpp"

namespace fenwick_sum_detail {
template <class A>
inline constexpr bool integer = (std::is_integral_v<A> && !std::is_same_v<A, bool>) ||
	std::is_same_v<A, __int128_t> || std::is_same_v<A, __uint128_t>;
template <bool Subtract = false, class A, class T>
void accumulate(A &value, const T &x) {
	if constexpr (integer<T> && integer<A> && std::numeric_limits<A>::is_signed) {
		if constexpr (Subtract) (void)__builtin_sub_overflow(value, x, &value);
		else (void)__builtin_add_overflow(value, x, &value);
	} else if constexpr (Subtract) value -= x;
	else value += x;
}
}

template <class T>
class FenwickSum {
	std::vector<T> data;

  public:
	FenwickSum() = default;
	explicit FenwickSum(int n) { assert(n >= 0); data.resize(n); }
	explicit FenwickSum(const std::vector<T> &a) { build(a); }
	void build(const std::vector<T> &a) {
		assert(a.size() <= static_cast<unsigned>(std::numeric_limits<int>::max()));
		data = a;
		constexpr unsigned step = sizeof(T) <= 8 ? 2 : 1;
		for (unsigned i = step; i <= data.size(); i += step) {
			if constexpr (step == 2) fenwick_sum_detail::accumulate(data[i - 1], data[i - 2]);
			unsigned p = i + (i & -i);
			if (p <= data.size()) fenwick_sum_detail::accumulate(data[p - 1], data[i - 1]);
		}
	}
	int size() const { return static_cast<int>(data.size()); }
	void add(int p, const T &x) {
		assert(0 <= p && p < size());
		for (unsigned i = unsigned(p) + 1; i <= data.size(); i += i & -i) fenwick_sum_detail::accumulate(data[i - 1], x);
	}
	void add_pair(int p, const T &x, int q, const T &y) {
		assert(0 <= p && p < size() && 0 <= q && q < size());
		unsigned shared = unsigned(p) | ((1u << std::bit_width(unsigned(p ^ q))) - 1);
		unsigned end = shared < data.size() ? shared : unsigned(data.size());
		for (unsigned i = p; i < end; i |= i + 1) fenwick_sum_detail::accumulate(data[i], x);
		for (unsigned i = q; i < end; i |= i + 1) fenwick_sum_detail::accumulate(data[i], y);
		if (shared >= data.size()) return;
		T both = x;
		fenwick_sum_detail::accumulate(both, y);
		if constexpr (std::is_integral_v<T>) if (both == 0) return;
		for (unsigned i = shared; i < data.size(); i |= i + 1) fenwick_sum_detail::accumulate(data[i], both);
	}
	T prefix(int r) const {
		assert(0 <= r && r <= size());
		T result{};
		for (; r; r &= r - 1) fenwick_sum_detail::accumulate(result, data[r - 1]);
		return result;
	}
	template <class Accum>
	Accum prod_as(int l, int r) const {
		assert(0 <= l && l <= r && r <= size());
		Accum result{};
		if (l == r) return result;
		unsigned shared = unsigned(l) & (std::numeric_limits<unsigned>::max() << std::bit_width(unsigned(l ^ r)));
		for (; unsigned(l) != shared; l &= l - 1) fenwick_sum_detail::accumulate<true>(result, data[l - 1]);
		for (; unsigned(r) != shared; r &= r - 1) fenwick_sum_detail::accumulate(result, data[r - 1]);
		return result;
	}
	T prod(int l, int r) const { return prod_as<T>(l, r); }
	int lower_bound(T target) const
		requires requires(const T &a, const T &b) { bool(a < b); bool(a <= b); }
	{
		if (target <= T{}) return 0;
		unsigned p = 0;
		for (unsigned step = std::bit_floor(unsigned(data.size())); step; step >>= 1) {
			unsigned next = p + step;
			if (next <= data.size() && data[next - 1] < target) {
				target -= data[next - 1];
				p = next;
			}
		}
		return int(p);
	}
};


#line 7 "data_structure/weighted_wavelet_matrix.hpp"
#include <optional>

template <class T = std::int64_t, class Count = std::int64_t,
		class Sum = std::conditional_t<(sizeof(T) < 8), std::int64_t, __int128_t>>
class WeightedWaveletMatrix {
	static_assert(!std::is_same_v<T, bool>);
	static constexpr bool supports_sum = std::is_integral_v<T> && sizeof(T) <= 8;
	static_assert(std::is_integral_v<Count> && std::is_signed_v<Count> && sizeof(Count) <= 8);
	static_assert(std::numeric_limits<Sum>::is_integer && std::numeric_limits<Sum>::is_signed);
	struct Node {
		Count count{};
		Sum sum{};
		Node &operator+=(const Node &x) { count += x.count; sum += x.sum; return *this; }
		Node &operator-=(const Node &x) { count -= x.count; sum -= x.sum; return *this; }
		friend Node operator-(Node a, const Node &b) { return a -= b; }
	};
	wavelet_detail::ValueIndex<T> index;
	std::vector<Count> weights;
	std::vector<QuadBitVector> bits;
	std::vector<std::array<int, 4>> middle;
	std::vector<FenwickSum<Count>> counts;
	FenwickSum<Count> last_bucket_counts;
	std::vector<FenwickSum<Sum>> sums;
	bool sum_ready = false;
	int levels = 0, ordered = 0;
	void check([[maybe_unused]] int l, [[maybe_unused]] int r) const { assert(0 <= l && l <= r && r <= size()); }
	[[gnu::noinline]] int order() const {
		return std::is_sorted(index.original.begin(), index.original.end()) ? 1
			: std::is_sorted(index.original.rbegin(), index.original.rend()) ? -1 : 0;
	}
	std::pair<int, int> ordered_interval(int l, int r, std::uint32_t low, std::uint32_t high) const {
		auto position = [&](std::uint32_t x) {
			if (index.values.size() == std::size_t(size())) return ordered > 0 ? int(x) : size() - int(x);
			if (!x) return ordered > 0 ? 0 : size();
			if (x == index.values.size()) return ordered > 0 ? size() : 0;
			if (ordered > 0) return int(std::lower_bound(index.original.begin(), index.original.end(), x) - index.original.begin());
			return size() - int(std::lower_bound(index.original.rbegin(), index.original.rend(), x) - index.original.rbegin());
		};
		int first = position(low), last = position(high);
		if (ordered < 0) std::swap(first, last);
		return {std::clamp(first, l, r), std::clamp(last, l, r)};
	}
	template <bool WithSum>
	Node row(int d, int l, int r) const {
		if constexpr (WithSum) return {counts[d].prod(l, r), sums[d].prod(l, r)};
		else return {counts[d].prod(l, r), Sum(0)};
	}
	void add(int d, int p, Node delta) {
		counts[d].add(p, delta.count);
		if (sum_ready) sums[d].add(p, delta.sum);
	}
	void add_pair(int d, int p, Node a, int q, Node b) {
		counts[d].add_pair(p, a.count, q, b.count);
		if (sum_ready) sums[d].add_pair(p, a.sum, q, b.sum);
	}
	void prepare_sum_impl() requires supports_sum {
		if (sum_ready) return;
		sums.resize(counts.size());
		std::vector<Sum> current(size()), next(size());
		for (int i = 0; i < size(); ++i) current[i] = Sum(index.values[index.original[i]]) * weights[i];
		sums[0].build(current);
		for (int d = 0; d < levels; ++d) {
			std::array<std::vector<Sum>, 3> zero;
			zero[0].reserve(middle[d][2]);
			zero[1].reserve(middle[d][1]);
			zero[2].reserve(middle[d][3] - middle[d][2]);
			auto cursor = middle[d];
			for (int i = 0; i < size(); ++i) {
				const auto &block = bits[d].blocks[i >> 6];
				int digit = ((block.low >> (i & 63)) & 1) | (((block.high >> (i & 63)) & 1) << 1);
				if (!(digit & 2)) zero[0].push_back(current[i]);
				if (!(digit & 1)) zero[1 + (digit >> 1)].push_back(current[i]);
				next[cursor[digit]++] = current[i];
			}
			for (int j = 0; j < 3; ++j) sums[3 * d + 1 + j].build(zero[j]);
			current.swap(next);
		}
		sum_ready = true;
	}

	template <bool Single = false, bool WithSum = true, class Choose>
	std::pair<std::uint32_t, Node> walk(int l, int r, Node total, Choose choose) const {
		std::uint32_t x = 0;
		for (int d = 0; d < levels && total.count; ++d) {
			if constexpr (Single) if (total.count == 1) return {x, total};
			int base = 3 * d + 1;
			int a = bits[d].below(l, 2), b = bits[d].below(r, 2);
			Node zero = row<WithSum>(base, a, b);
			bool high = choose(zero, total);
			total = high ? total - zero : zero;
			int high_l = high ? l - a : a, high_r = high ? r - b : b;
			int c = bits[d].rank(l, 2 * high), e = bits[d].rank(r, 2 * high);
			zero = row<WithSum>(base + 1 + high, c, e);
			bool low = choose(zero, total);
			total = low ? total - zero : zero;
			int digit = 2 * high + low;
			x = (x << 2) | digit;
			l = middle[d][digit] + (low ? high_l - c : c);
			r = middle[d][digit] + (low ? high_r - e : e);
		}
		return {x, total};
	}
	template <bool WithSum = false>
	Node less_than(int l, int r, std::uint32_t x, int first = 0) const {
		if (!x || l == r) return {};
		if constexpr (WithSum) assert(sum_ready);
		if (x >= index.values.size()) return row<WithSum>(0, l, r);
		if (ordered) [[unlikely]] {
			auto [a, b] = ordered_interval(l, r, 0, x);
			return row<WithSum>(0, a, b);
		}
		Node answer{};
		for (int d = first; d < levels && l < r; ++d) {
			int digit = (x >> (2 * (levels - 1 - d))) & 3, high = digit >> 1, low = digit & 1;
			int a = bits[d].below(l, 2), b = bits[d].below(r, 2), base = 3 * d + 1;
			if (high) answer += row<WithSum>(base, a, b);
			int c = bits[d].rank(l, 2 * high), e = bits[d].rank(r, 2 * high);
			if (low) answer += row<WithSum>(base + 1 + high, c, e);
			l = middle[d][digit] + (low ? (high ? l - a : a) - c : c);
			r = middle[d][digit] + (low ? (high ? r - b : b) - e : e);
		}
		return answer;
	}

	template <bool WithSum = false>
	Node between(int l, int r, std::uint32_t low, std::uint32_t high) const {
		if (low == high || l == r) return {};
		if constexpr (WithSum) assert(sum_ready);
		if (ordered) [[unlikely]] {
			auto [a, b] = ordered_interval(l, r, low, high);
			return row<WithSum>(0, a, b);
		}
		if (!low || high == index.values.size()) return less_than<WithSum>(l, r, high) - less_than<WithSum>(l, r, low);
		int common = levels - (std::bit_width(low ^ high) + 1) / 2;
		for (int d = 0; d < common; ++d) {
			int digit = (low >> (2 * (levels - 1 - d))) & 3;
			l = middle[d][digit] + bits[d].rank(l, digit);
			r = middle[d][digit] + bits[d].rank(r, digit);
		}
		return less_than<WithSum>(l, r, high, common) - less_than<WithSum>(l, r, low, common);
	}

	template <bool Largest>
	Sum selected_sum(int l, int r, Count k, Node total) const {
		assert(0 <= k && k <= total.count);
		if (!k) return 0;
		if (k == total.count) return total.sum;
		if (ordered) [[unlikely]] {
			bool forward = Largest ? ordered < 0 : ordered > 0;
			Count before = counts[0].prefix(l);
			int p = counts[0].lower_bound(forward ? before + k : before + (total.count - k) + 1);
			auto rest = forward ? row<true>(0, l, p) : row<true>(0, p + 1, r);
			return rest.sum + Sum(access(p)) * (k - rest.count);
		}
		Sum answer = 0;
		auto [x, leaf] = walk<true>(l, r, total, [&](Node zero, Node all) {
			Node preferred = Largest ? all - zero : zero;
			bool skip = k >= preferred.count;
			if (skip) k -= preferred.count, answer += preferred.sum;
			return Largest != skip;
		});
		return answer + (leaf.count == 1 ? leaf.sum : Sum(index.values[x])) * k;
	}
	template <bool Largest, bool Lower>
	Count sum_bound(int l, int r, Sum target) const {
		check(l, r);
		if constexpr (Lower) {
			if (target <= 0) return 0;
		} else if (target < 0) return -1;
		if (l == r) return Lower ? -1 : 0;
		assert(index.values.front() >= 0);
		assert(sum_ready);
		Node total = row<true>(0, l, r);
		if constexpr (Lower) {
			if (total.sum < target) return -1;
		} else if (total.sum <= target) return total.count;
		if (ordered) [[unlikely]] {
			bool forward = Largest ? ordered < 0 : ordered > 0;
			Sum boundary = forward ? sums[0].prefix(l) + target + !Lower : sums[0].prefix(r) - target + Lower;
			int p = sums[0].lower_bound(boundary);
			auto rest = forward ? row<true>(0, l, p) : row<true>(0, p + 1, r);
			Sum remaining = target - rest.sum, value = Sum(access(p));
			return rest.count + Count(remaining / value) + (Lower && remaining % value != 0);
		}
		Count answer = 0;
		auto [x, leaf] = walk<true>(l, r, total, [&](Node zero, Node all) {
			Node preferred = Largest ? all - zero : zero;
			bool skip = Lower ? preferred.sum < target : preferred.sum <= target;
			if (skip) target -= preferred.sum, answer += preferred.count;
			return Largest != skip;
		});
		Sum value = leaf.count == 1 ? leaf.sum : Sum(index.values[x]);
		return answer + Count(target / value) + (Lower && target % value != 0);
	}

  public:
	using value_type = T;
	using count_type = Count;
	using sum_type = Sum;
	WeightedWaveletMatrix() { build({}, {}); }
	explicit WeightedWaveletMatrix(const std::vector<T> &a) { build(a, std::vector<Count>(a.size(), 1)); }
	WeightedWaveletMatrix(const std::vector<T> &a, const std::vector<Count> &w, bool with_sum = supports_sum) { build(a, w, with_sum); }
	void prepare_sum() requires supports_sum { prepare_sum_impl(); }
	void build(const std::vector<T> &a, const std::vector<Count> &w, bool with_sum = supports_sum) {
		assert(a.size() == w.size() && a.size() <= std::size_t(std::numeric_limits<int>::max()));
		index.build(a);
		weights = w;
		ordered = order();
		levels = ordered || index.values.size() <= 1 ? 0 : (std::bit_width(unsigned(index.values.size() - 1)) + 1) / 2;
		bits.clear();
		bits.reserve(levels);
		middle.resize(levels);
		counts.clear();
		counts.resize(3 * levels + 1);
		sums.clear();
		sum_ready = false;
		std::vector<Count> root = w;
		for (int i = 0; i < size(); ++i) {
			assert(w[i] >= 0);
		}
		counts[0].build(root);
		std::vector<std::uint32_t> current = index.original, next(a.size());
		std::vector<Count> next_weights(a.size());
		for (int d = 0; d < levels; ++d) {
			int shift = 2 * (levels - 1 - d);
			bits.emplace_back(size());
			bits.back().build(current, shift);
			auto totals = bits.back().ranks(size());
			middle[d] = {0, totals[0], totals[0] + totals[1], totals[0] + totals[1] + totals[2]};
			std::array<std::vector<Count>, 3> zero;
			zero[0].reserve(middle[d][2]);
			zero[1].reserve(totals[0]);
			zero[2].reserve(totals[2]);
			auto cursor = middle[d];
			for (int i = 0; i < size(); ++i) {
				int digit = (current[i] >> shift) & 3;
				Count node = root[i];
				if (!(digit & 2)) zero[0].push_back(node);
				if (!(digit & 1)) zero[1 + (digit >> 1)].push_back(node);
				int p = cursor[digit]++;
				next[p] = current[i], next_weights[p] = node;
			}
			for (int j = 0; j < 3; ++j) counts[3 * d + 1 + j].build(zero[j]);
			current.swap(next), root.swap(next_weights);
		}
		if (levels) {
			next_weights.assign(root.begin() + middle.back()[3], root.end());
			last_bucket_counts.build(next_weights);
		} else last_bucket_counts = {};
		if constexpr (supports_sum) {
			if (with_sum) prepare_sum();
		} else assert(!with_sum);
	}
	void build(const std::vector<T> &a) { build(a, std::vector<Count>(a.size(), 1)); }
	int size() const { return index.n; }
	bool empty() const { return size() == 0; }
	T access(int p) const {
		assert(0 <= p && p < size());
		return index.values[index.original[p]];
	}
	T operator[](int p) const { return access(p); }
	Count weight(int p) const {
		assert(0 <= p && p < size());
		return weights[p];
	}
	void add_weight(int p, Count delta) {
		assert(0 <= p && p < size());
		assert(delta >= -weights[p] && (delta <= 0 || weights[p] <= std::numeric_limits<Count>::max() - delta));
		if (!delta) return;
		weights[p] += delta;
		std::uint32_t x = index.original[p];
		Node change{delta, Sum(0)};
		if constexpr (supports_sum) change.sum = sum_ready ? Sum(__int128_t(index.values[x]) * delta) : Sum(0);
		add(0, p, change);
		for (int d = 0; d < levels; ++d) {
			int digit = (x >> (2 * (levels - 1 - d))) & 3;
			int rank = bits[d].rank(p, digit);
			if (!(digit & 2)) add(3 * d + 1, bits[d].below(p, 2), change);
			if (!(digit & 1)) add(3 * d + 2 + (digit >> 1), rank, change);
			p = middle[d][digit] + rank;
		}
		if (levels && (x & 3) == 3) last_bucket_counts.add(p - middle.back()[3], delta);
	}
	void set_weight(int p, Count value) { assert(value >= 0); add_weight(p, value - weight(p)); }
	void move_weight(int from, int to, Count amount) {
		assert(0 <= from && from < size() && 0 <= to && to < size());
		assert(0 <= amount && amount <= weights[from]);
		if (from == to || !amount) return;
		assert(weights[to] <= std::numeric_limits<Count>::max() - amount);
		weights[from] -= amount;
		weights[to] += amount;
		std::uint32_t x = index.original[from], y = index.original[to];
		Node minus{Count(-amount), Sum(0)}, plus{amount, Sum(0)};
		if constexpr (supports_sum) {
			minus.sum = sum_ready ? Sum(-__int128_t(index.values[x]) * amount) : Sum(0);
			plus.sum = sum_ready ? Sum(index.values[y]) * amount : Sum(0);
		}
		add_pair(0, from, minus, to, plus);
		for (int d = 0; d < levels; ++d) {
			int shift = 2 * (levels - 1 - d), a = (x >> shift) & 3, b = (y >> shift) & 3;
			int p = bits[d].rank(from, a), q = bits[d].rank(to, b), base = 3 * d + 1;
			if (!(a & 2) && !(b & 2)) add_pair(base, bits[d].below(from, 2), minus, bits[d].below(to, 2), plus);
			else if (!(a & 2)) add(base, bits[d].below(from, 2), minus);
			else if (!(b & 2)) add(base, bits[d].below(to, 2), plus);
			if (!(a & 1) && a == b) add_pair(base + 1 + (a >> 1), p, minus, q, plus);
			else {
				if (!(a & 1)) add(base + 1 + (a >> 1), p, minus);
				if (!(b & 1)) add(base + 1 + (b >> 1), q, plus);
			}
			from = middle[d][a] + p, to = middle[d][b] + q;
		}
		if (levels) {
			bool from_last = (x & 3) == 3, to_last = (y & 3) == 3;
			int offset = middle.back()[3];
			if (from_last && to_last) last_bucket_counts.add_pair(from - offset, minus.count, to - offset, plus.count);
			else if (from_last) last_bucket_counts.add(from - offset, minus.count);
			else if (to_last) last_bucket_counts.add(to - offset, plus.count);
		}
	}
	Count count(int l, int r) const { check(l, r); return counts[0].prod(l, r); }
	Count count(int l, int r, const T &x) const {
		check(l, r);
		if (l == r) return 0;
		auto c = index.code(x);
		if (c == index.values.size() || !wavelet_detail::equivalent(index.values[c], x)) return 0;
		if (ordered) [[unlikely]] {
			auto [a, b] = ordered_interval(l, r, c, c + 1);
			return counts[0].prod(a, b);
		}
		const int last = levels - 1;
		for (int d = 0; d < last && l < r; ++d) {
			int digit = (c >> (2 * (last - d))) & 3;
			l = middle[d][digit] + bits[d].rank(l, digit);
			r = middle[d][digit] + bits[d].rank(r, digit);
		}
		if (l == r) return 0;
		int digit = c & 3;
		const auto &last_bits = bits[last];
		int base = 3 * last + 1;
		if (digit == 1)
			return counts[base].prod(last_bits.below(l, 2), last_bits.below(r, 2)) -
				counts[base + 1].prod(last_bits.rank(l, 0), last_bits.rank(r, 0));
		int a = last_bits.rank(l, digit), b = last_bits.rank(r, digit);
		if (digit == 3) return last_bucket_counts.prod(a, b);
		return counts[base + 1 + (digit >> 1)].prod(a, b);
	}
	Count rank(const T &x, int r) const { return count(0, r, x); }
	Count range_freq(int l, int r, const T &upper) const { check(l, r); return less_than(l, r, index.code(upper)).count; }
	Count range_freq(int l, int r, const T &lower, const T &upper) const {
		check(l, r);
		return lower < upper ? between(l, r, index.code(lower), index.code(upper)).count : 0;
	}
	Sum range_sum(int l, int r) const requires supports_sum { check(l, r); assert(sum_ready); return sums[0].prod(l, r); }
	Sum range_sum(int l, int r, const T &upper) const requires supports_sum { check(l, r); return less_than<true>(l, r, index.code(upper)).sum; }
	Sum range_sum(int l, int r, const T &lower, const T &upper) const requires supports_sum {
		check(l, r);
		return lower < upper ? between<true>(l, r, index.code(lower), index.code(upper)).sum : 0;
	}
	T kth_smallest(int l, int r, Count k) const {
		check(l, r);
		Node total{counts[0].prod(l, r), Sum(0)};
		assert(0 <= k && k < total.count);
		if (ordered) [[unlikely]] {
			Count before = counts[0].prefix(l);
			return access(counts[0].lower_bound(ordered > 0 ? before + k + 1 : before + (total.count - k)));
		}
		auto [x, leaf] = walk<false, false>(l, r, total, [&](Node zero, Node) {
			bool one = k >= zero.count;
			if (one) k -= zero.count;
			return one;
		});
		return index.values[x];
	}
	T kth_largest(int l, int r, Count k) const { return kth_smallest(l, r, count(l, r) - 1 - k); }
	std::optional<T> prev_value(int l, int r, const T &upper) const {
		Count k = range_freq(l, r, upper);
		return k ? std::optional<T>(kth_smallest(l, r, k - 1)) : std::nullopt;
	}
	std::optional<T> next_value(int l, int r, const T &lower) const {
		Count k = range_freq(l, r, lower);
		return k < count(l, r) ? std::optional<T>(kth_smallest(l, r, k)) : std::nullopt;
	}
	Sum sum_smallest(int l, int r, Count k) const requires supports_sum { check(l, r); assert(sum_ready); return selected_sum<false>(l, r, k, row<true>(0, l, r)); }
	Sum sum_largest(int l, int r, Count k) const requires supports_sum { check(l, r); assert(sum_ready); return selected_sum<true>(l, r, k, row<true>(0, l, r)); }
	Count min_count_smallest(int l, int r, Sum target) const requires supports_sum { return sum_bound<false, true>(l, r, target); }
	Count min_count_largest(int l, int r, Sum target) const requires supports_sum { return sum_bound<true, true>(l, r, target); }
	Count max_count_smallest(int l, int r, Sum budget) const requires supports_sum { return sum_bound<false, false>(l, r, budget); }
	Count max_count_largest(int l, int r, Sum budget) const requires supports_sum { return sum_bound<true, false>(l, r, budget); }
};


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


#line 1 "components/radix_sort.hpp"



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


#line 5 "test/weighted_wavelet_matrix_rectangle.test.cpp"

int main() {
	FastInput input;
	FastOutput output;
	int n = 0, q = 0;
	input.read(n); input.read(q);
	struct Query { int type, x, y, r, u; std::uint32_t weight; };
	std::vector<Query> queries(q);
	std::vector<int> xs, values;
	std::vector<std::int64_t> weights;
	{
		struct Point { int x, y, id; std::uint32_t weight; };
		std::vector<Point> points(n);
		for (auto &p : points) input.read(p.x), input.read(p.y), input.read(p.weight), p.id = -1;
		for (int i = 0; i < q; ++i) {
			auto &z = queries[i];
			input.read(z.type); input.read(z.x); input.read(z.y);
			if (!z.type) input.read(z.weight), points.push_back({z.x, z.y, i, 0});
			else input.read(z.r), input.read(z.u);
		}
		stable_radix_sort<11>(points, [](const Point &p) { return (std::uint64_t(std::uint32_t(p.x)) << 32) | std::uint32_t(p.y); });
		xs.reserve(points.size()); values.reserve(points.size()); weights.reserve(points.size());
		int previous_x = -1, previous_y = -1;
		for (auto p : points) {
			if (!xs.empty() && p.x == previous_x && p.y == previous_y) weights.back() += p.weight;
			else xs.push_back(p.x), values.push_back(p.y), weights.push_back(p.weight);
			previous_x = p.x; previous_y = p.y;
			if (p.id >= 0) queries[p.id].x = int(weights.size()) - 1;
		}
	}
	{
		std::vector<std::pair<int, int>> bounds;
		for (int i = 0; i < q; ++i) if (queries[i].type) {
			bounds.emplace_back(queries[i].x, i * 2);
			bounds.emplace_back(queries[i].r, i * 2 + 1);
		}
		stable_radix_sort<11>(bounds, [](const auto &v) { return unsigned(v.first); });
		int p = 0;
		for (auto [x, id] : bounds) {
			while (p < int(xs.size()) && xs[p] < x) ++p;
			if (id & 1) queries[id / 2].r = p;
			else queries[id / 2].x = p;
		}
	}
	WeightedWaveletMatrix<int, std::int64_t, __int128_t> wm(values, weights, false);
	for (auto z : queries) {
		if (!z.type) wm.add_weight(z.x, z.weight);
		else output.println(wm.range_freq(z.x, z.r, z.y, z.u));
	}
}
