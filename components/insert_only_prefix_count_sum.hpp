#ifndef INSERT_ONLY_PREFIX_COUNT_SUM_HPP
#define INSERT_ONLY_PREFIX_COUNT_SUM_HPP

#include "aligned_allocator.hpp"
#include "fenwick_sum.hpp"
#include <algorithm>
#include <array>
#include <bit>
#include "assert.hpp"
#include <cstdint>
#include <vector>
#if defined(__x86_64__) || defined(__i386__)
#include <immintrin.h>
#endif

namespace insert_only_prefix_detail {
inline constexpr int level_count = 4, block_bits = 4 * level_count, block_size = 1 << block_bits;
struct CountSum {
	__int128_t sum = 0;
	int count = 0;
	CountSum &operator+=(const CountSum &other) { sum += other.sum; count += other.count; return *this; }
	CountSum &operator-=(const CountSum &other) { sum -= other.sum; count -= other.count; return *this; }
};
class Packed {
	std::array<std::vector<std::uint64_t, AlignedAllocator<std::uint64_t>>, level_count> levels;
	FenwickSum<CountSum> coarse;
	std::vector<CountSum> heads;
	__int128_t base;
	std::uint64_t sum_mask;
	int sum_bits;
	[[maybe_unused]] bool vectorized = false;
	void update(unsigned block, std::uint64_t delta) {
		if (coarse.size()) coarse.add(block, {delta, 1});
		else for (unsigned i = block + 1; i < heads.size(); ++i) heads[i] += {delta, 1};
	}
	std::uint64_t local(unsigned p) const {
		std::uint64_t encoded = levels[0][p];
#pragma GCC unroll 3
		for (int level = 1; level < level_count; ++level) encoded += levels[level][p >> (4 * level)];
		return encoded;
	}
	static void add_scalar(std::uint64_t *values, int first, std::uint64_t delta) {
		for (int i = first; i < 16; ++i) values[i] += delta;
	}
#if defined(__x86_64__) || defined(__i386__)
	__attribute__((target("avx2"), always_inline)) static void add_avx2(std::uint64_t *values, int first, std::uint64_t delta) {
#if defined(__AVX512F__)
		auto change = _mm512_set1_epi64(static_cast<long long>(delta));
		unsigned mask = 0xffffu << first;
		for (int i : {0, 8}) {
			auto p = values + i;
			auto v = _mm512_load_si512(p);
			_mm512_store_si512(p, _mm512_mask_add_epi64(v, mask >> i, v, change));
		}
#else
		auto start = _mm256_set1_epi64x(first - 1);
		auto change = _mm256_set1_epi64x(static_cast<long long>(delta));
#pragma GCC unroll 4
		for (int i = 0; i < 16; i += 4) {
			auto p = reinterpret_cast<__m256i *>(values + i);
			auto active = _mm256_cmpgt_epi64(_mm256_setr_epi64x(i, i + 1, i + 2, i + 3), start);
			_mm256_store_si256(p, _mm256_add_epi64(_mm256_load_si256(p), _mm256_and_si256(change, active)));
		}
#endif
	}
	__attribute__((target("avx2"))) void insert_avx2(unsigned p, std::uint64_t delta) {
		auto encoded = (std::uint64_t(1) << sum_bits) + delta;
		add_avx2(levels[0].data() + (p & ~15u), p & 15, encoded);
#pragma GCC unroll 3
		for (int level = 1; level < level_count; ++level)
			add_avx2(levels[level].data() + ((p >> (4 * level)) & ~15u), ((p >> (4 * level)) & 15) + 1, encoded);
		update(p >> block_bits, delta);
	}
#endif

  public:
	Packed(int n, __int128_t minimum, int bits) : base(minimum), sum_mask((std::uint64_t(1) << bits) - 1), sum_bits(bits) {
		assert(n >= 0 && 0 < bits && bits < 64);
		int blocks = (std::size_t(n) + block_size - 1) >> block_bits;
		if (blocks <= 16) heads.resize(blocks);
		else coarse = FenwickSum<CountSum>(blocks);
		for (int level = 0; level < level_count; ++level) levels[level].resize(16 * ((std::size_t(n) + (std::size_t(1) << (4 * (level + 1))) - 1) >> (4 * (level + 1))));
#if defined(__x86_64__) || defined(__i386__)
#if defined(__AVX2__)
		vectorized = true;
#else
		vectorized = __builtin_cpu_supports("avx2");
#endif
#endif
	}
	void insert(int p, std::uint64_t delta) {
#if defined(__x86_64__) || defined(__i386__)
		if (vectorized) { insert_avx2(unsigned(p), delta); return; }
#endif
		auto encoded = (std::uint64_t(1) << sum_bits) + delta;
		add_scalar(levels[0].data() + (p & ~15u), p & 15, encoded);
		for (int level = 1; level < level_count; ++level)
			add_scalar(levels[level].data() + ((unsigned(p) >> (4 * level)) & ~15u), ((unsigned(p) >> (4 * level)) & 15) + 1, encoded);
		update(unsigned(p) >> block_bits, delta);
	}
#if defined(__GNUC__) || defined(__clang__)
	void prefetch(int r) const {
		if (r) __builtin_prefetch(&levels[0][r - 1]);
	}
#endif
	CountSum prefix(int r) const {
		if (!r) return {};
		unsigned p = unsigned(r - 1);
		std::uint64_t encoded = local(p);
		auto result = coarse.size() ? coarse.prefix(p >> block_bits) : heads[p >> block_bits];
		result.count += int(encoded >> sum_bits);
		result.sum = __int128_t(result.sum + (encoded & sum_mask) + __uint128_t(base) * result.count);
		return result;
	}
	[[gnu::always_inline]] CountSum fold(int l, int r) const {
		if (!l) return prefix(r);
		unsigned a = unsigned(l - 1), b = unsigned(r - 1);
		auto right = local(b), left = local(a);
		if (heads.size() == 1) {
			auto encoded = right - left;
			int count = int(encoded >> sum_bits);
			return {__int128_t((encoded & sum_mask) + __uint128_t(base) * count), count};
		}
		CountSum result;
		if (coarse.size()) result = coarse.prod(a >> block_bits, b >> block_bits);
		else {
			result = heads[b >> block_bits];
			result -= heads[a >> block_bits];
		}
		result.count += int(right >> sum_bits) - int(left >> sum_bits);
		result.sum = __int128_t(result.sum + (right & sum_mask) - (left & sum_mask) + __uint128_t(base) * result.count);
		return result;
	}
};
}

#endif
