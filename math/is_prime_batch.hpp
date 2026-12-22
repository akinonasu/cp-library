#ifndef CP_IS_PRIME_BATCH_HPP
#define CP_IS_PRIME_BATCH_HPP

#include "is_prime.hpp"
#include "../components/is_prime_batch_bases.hpp"
#include <span>
#include <vector>
#if defined(__AVX2__)
#include <immintrin.h>
#endif

namespace is_prime_batch_detail {
using U = std::uint64_t;
using W = __uint128_t;
inline constexpr int lanes = 4;
inline constexpr int block = 512;
static_assert(block % lanes == 0);

struct Candidate {
	using U = std::uint64_t;
	U mod, inverse, one, r2, d;
	int s, index;

	void init(U n, int i) {
		index = i;
		mod = n;
		inverse = (3 * n) ^ 2;
#pragma GCC unroll 4
		for (int j = 0; j < 4; ++j) inverse *= 2 - n * inverse;
		one = -n % n;
		r2 = W(one) * one % n;
		s = std::countr_zero(n - 1);
		d = (n - 1) >> s;
	}
	[[gnu::always_inline]] U mul(U a, U b) const {
		W x = W(a) * b;
		return U(x >> 64) + mod - U((W(U(x) * inverse) * mod) >> 64);
	}
	bool passes(U x) const {
		return is_prime_detail::witness(*this, x, s, [&](U a, U b) { return mul(a, b); });
	}
};

#if defined(__AVX2__) && defined(__GNUC__) && !defined(__clang__)
#pragma GCC push_options
#pragma GCC optimize("O3")
#endif

template<int width, class Step>
[[gnu::always_inline]] inline void test_second_base(const Candidate *a, std::uint8_t *result, Step step) {
	U x[width], powers[width][8];
#pragma GCC unroll 8
	for (int i = 0; i < width; ++i) {
		auto *p = powers[i];
		p[0] = a[i].one;
		p[1] = a[i].mul(second_base(a[i].mod), a[i].r2);
#pragma GCC unroll 6
		for (int j = 2; j < 8; ++j) p[j] = a[i].mul(p[j / 2], p[(j + 1) / 2]);
		x[i] = p[a[i].d >> 57];
	}
	for (int bit = 54; bit >= 0; bit -= 3) {
#pragma GCC unroll 3
		for (int j = 2; j >= 0; --j) {
			step(bit + j);
#pragma GCC unroll 8
			for (int i = 0; i < width; ++i) x[i] = a[i].mul(x[i], x[i]);
		}
#pragma GCC unroll 8
		for (int i = 0; i < width; ++i) x[i] = a[i].mul(x[i], powers[i][(a[i].d >> bit) & 7]);
	}
	for (int i = 0; i < width; ++i) result[a[i].index] = a[i].passes(x[i]);
}

#if defined(__AVX2__)
struct Base2x4 {
	using V = __m256i;
	V n, upper, inverse, bias, offset, exponent, x;
	static V product(V a, V b) { return _mm256_mul_epu32(a, b); }
	static V high32(V a) { return _mm256_srli_epi64(a, 32); }
	void init(const Candidate *a, int bits) {
		n = _mm256_setr_epi64x(a[0].mod, a[1].mod, a[2].mod, a[3].mod);
		inverse = _mm256_setr_epi64x(a[0].inverse, a[1].inverse, a[2].inverse, a[3].inverse);
		exponent = _mm256_setr_epi64x(a[0].d, a[1].d, a[2].d, a[3].d);
		upper = high32(n);
		auto adjust = upper + _mm256_set1_epi64x(1);
		bias = _mm256_slli_epi64(adjust, 32);
		offset = n - adjust;
		auto initial = [&](int i) { return a[i].mul(U(1) << (a[i].d >> bits), a[i].r2); };
		x = _mm256_setr_epi64x(initial(0), initial(1), initial(2), initial(3));
	}
	[[gnu::always_inline]] void step(int bit) {
		V h = high32(x), low_square = product(x, x), mid = product(x, h);
		V q = product(low_square, inverse);
		V carry = high32(low_square) - high32(product(q, n));
		V t = _mm256_add_epi64(mid + mid, bias - product(q, upper) + carry);
		V r = product(t, inverse);
		V square = product(h, h) + offset - product(r, upper) + high32(t) - high32(product(r, n));
		V shift = _mm256_srl_epi64(exponent, _mm_cvtsi32_si128(bit)) & _mm256_set1_epi64x(1);
		x = _mm256_sllv_epi64(square, shift);
	}
};

template<bool paired>
inline void filter(const Candidate *fresh, const Candidate *pending, std::uint8_t *result, U *x) {
	constexpr int groups = paired ? 2 : 4;
	Base2x4 v[groups];
#pragma GCC unroll 4
	for (int i = 0; i < groups; ++i) v[i].init(fresh + 4 * i, paired ? 57 : 53);
	auto step = [&](int bit) {
#pragma GCC unroll 4
		for (int i = 0; i < groups; ++i) v[i].step(bit);
	};
	if constexpr (paired) test_second_base<8>(pending, result, step);
	else for (int bit = 52; bit >= 0; --bit) step(bit);
	for (int i = 0; i < groups; ++i) _mm256_storeu_si256(reinterpret_cast<__m256i *>(x + 4 * i), v[i].x);
}
#endif

inline void solve(const U *values, int size, std::uint8_t *result) {
	int count = 0;
	Candidate work[block + 16];
	for (int i = 0; i < size; ++i) {
		U n = values[i];
		if (n < (U(1) << 32) || n >= (U(1) << 60)) {
			result[i] = is_prime(n);
			continue;
		}
		if (!(n & 1) || n % 3 == 0 || n % 5 == 0 || n % 7 == 0 || n % 11 == 0 || n % 13 == 0 || n % 17 == 0) continue;
		work[count++].init(n, i);
	}
	if (!count) return;
	int head = 0, tail = 0;
#if defined(__AVX2__)
	std::fill_n(work + count, 15, work[0]);
	for (int start = 0; start < count;) {
		U x[16];
		int width = 16;
		if (tail - head >= 8) {
			filter<true>(work + start, work + head, result, x);
			head += 8;
			width = 8;
		} else filter<false>(work + start, nullptr, result, x);
		for (int i = 0; i < std::min(width, count - start); ++i) {
			const auto &m = work[start + i];
			if (x[i] >= 2 * m.mod) x[i] -= 2 * m.mod;
			if (m.passes(x[i])) work[tail++] = m;
		}
		start += width;
	}
#else
	for (int i = count; i % lanes; ++i) work[i] = work[0];
	for (int start = 0; start < count; start += lanes) {
		const auto *a = work + start;
		U x[lanes];
#pragma GCC unroll 4
		for (int i = 0; i < lanes; ++i) x[i] = a[i].mul(U(1) << (a[i].d >> 53), a[i].r2);
		for (int bit = 52; bit >= 0; --bit) {
#pragma GCC unroll 4
			for (int i = 0; i < lanes; ++i) x[i] = a[i].mul(x[i], x[i] << ((a[i].d >> bit) & 1));
		}
		for (int i = 0; i < lanes; ++i)
			if (start + i < count && a[i].passes(x[i])) work[tail++] = a[i];
	}
#endif
	for (int i = tail; (i - head) % lanes; ++i) work[i] = work[head];
	for (; head < tail; head += lanes) test_second_base<lanes>(work + head, result, [](int) {});
}

#if defined(__AVX2__) && defined(__GNUC__) && !defined(__clang__)
#pragma GCC pop_options
#endif
}

inline std::vector<std::uint8_t> is_prime_batch(std::span<const std::uint64_t> values) {
	std::vector<std::uint8_t> result(values.size());
	auto out = result.data();
	while (!values.empty()) {
		auto size = std::min<std::size_t>(values.size(), is_prime_batch_detail::block);
		is_prime_batch_detail::solve(values.data(), int(size), out);
		values = values.subspan(size);
		out += size;
	}
	return result;
}

#endif
