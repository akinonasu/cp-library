#ifndef MINT_FACTORIALS_HPP
#define MINT_FACTORIALS_HPP

#include "mint_arithmetic.hpp"

namespace mint_detail {

#if CP_X86

__attribute__((target("avx2"))) inline void factorial_transpose4(Ops::I8* x) {
	const auto a = _mm256_unpacklo_epi32(x[0], x[1]), b = _mm256_unpackhi_epi32(x[0], x[1]);
	const auto c = _mm256_unpacklo_epi32(x[2], x[3]), d = _mm256_unpackhi_epi32(x[2], x[3]);
	x[0] = _mm256_unpacklo_epi64(a, c);
	x[1] = _mm256_unpackhi_epi64(a, c);
	x[2] = _mm256_unpacklo_epi64(b, d);
	x[3] = _mm256_unpackhi_epi64(b, d);
}

__attribute__((target("avx2"))) inline void factorial_transpose(Ops::I8 (&x)[8]) {
	factorial_transpose4(x);
	factorial_transpose4(x + 4);
	for (int i = 0; i < 4; ++i) {
		const auto a = x[i], b = x[i + 4];
		x[i] = _mm256_permute2x128_si256(a, b, 0x20);
		x[i + 4] = _mm256_permute2x128_si256(a, b, 0x31);
	}
}

__attribute__((target("avx2"))) inline void factorial_store4(Ops::U* out, int chunk, Ops::I8 (&x)[4]) {
	factorial_transpose4(x);
#pragma GCC unroll 4
	for (int i = 0; i < 4; ++i) {
		_mm_storeu_si128(reinterpret_cast<__m128i*>(out + i * chunk), _mm256_castsi256_si128(x[i]));
		_mm_storeu_si128(reinterpret_cast<__m128i*>(out + (i + 4) * chunk), _mm256_extracti128_si256(x[i], 1));
	}
}

template<bool reverse>
__attribute__((target("avx2"))) inline void factorial_chain(Ops::U* out, int chunk, Ops::I8 value, Ops::I8 factor) {
	using I = Ops::I8;
	I step = _mm256_set1_epi32(Ops::one);
	I order = _mm256_setr_epi32(7, 6, 5, 4, 3, 2, 1, 0);
	for (int j = 0; j < chunk; j += 8) {
		I block[8];
		for (int k = 0; k < 8; ++k) {
			block[k] = value;
			value = Ops::mul8(value, factor);
			if constexpr (reverse) factor = Ops::sub8(factor, step);
			else factor = Ops::add8(factor, step);
		}
		factorial_transpose(block);
		for (int k = 0; k < 8; ++k) {
			if constexpr (reverse) Ops::store8(out + (k + 1) * chunk - j - 8, _mm256_permutevar8x32_epi32(block[k], order));
			else Ops::store8(out + k * chunk + j, block[k]);
		}
	}
}

__attribute__((target("avx2"))) inline void factorials8(Ops::U* fact, Ops::U* invfact, int n) {
	using I = Ops::I8;
	using U = Ops::U;
	const int chunk = n / 256 * 8, covered = chunk * 32;
	alignas(32) U factor[32], products[32], starts[33], inverse[33];
	I p[4], x[4], step = _mm256_set1_epi32(Ops::one);
	for (int i = 0; i < 32; ++i) factor[i] = Ops::in(i * chunk + 1);
	for (int k = 0; k < 4; ++k) p[k] = _mm256_set1_epi32(Ops::one), x[k] = Ops::load8(factor + 8 * k);
#pragma GCC unroll 4
	for (int i = 0; i < chunk; ++i) {
		for (int k = 0; k < 4; ++k) p[k] = Ops::mul8(p[k], x[k]), x[k] = Ops::add8(x[k], step);
	}
	for (int k = 0; k < 4; ++k) Ops::store8(products + 8 * k, p[k]);
	starts[0] = Ops::one;
	for (int i = 0; i < 32; ++i) starts[i + 1] = Ops::mul(starts[i], products[i]);
	U last = starts[32];
	for (int i = covered; i < n; ++i) fact[i] = last, last = Ops::mul(last, Ops::in(i + 1));
	last = mint::word(last).inv().v;
	for (int i = n - 1; i >= covered; --i) last = Ops::mul(last, Ops::in(i + 1)), invfact[i] = last;
	inverse[32] = last;
	for (int i = 31; i >= 0; --i) inverse[i] = Ops::mul(inverse[i + 1], products[i]);
	const I offset = _mm256_set1_epi32(Ops::in(chunk - 1));
	for (int k = 0; k < 32; k += 8) {
		I a = Ops::load8(factor + k), f = Ops::load8(starts + k);
		const I end = Ops::add8(a, offset);
		I b = Ops::sub8(end, step), g = Ops::mul8(Ops::load8(inverse + k + 1), end);
		for (int j = 0; j < chunk; j += 4) {
			I left[4], right[4];
#pragma GCC unroll 4
			for (int i = 0; i < 4; ++i) {
				left[i] = f;
				right[3 - i] = g;
				f = Ops::mul8(f, a);
				g = Ops::mul8(g, b);
				a = Ops::add8(a, step);
				b = Ops::sub8(b, step);
			}
			factorial_store4(fact + k * chunk + j, chunk, left);
			factorial_store4(invfact + (k + 1) * chunk - j - 4, chunk, right);
		}
	}
}
#endif

inline void factorials(Ops::U* fact, Ops::U* invfact, int n) {
	if (!n) return;
#if CP_X86
	if (n >= 256 && Ops::vectorized()) {
		factorials8(fact, invfact, n);
		return;
	}
#endif
	Ops::U value = Ops::one;
	for (int i = 0; i < n; ++i) fact[i] = value, value = Ops::mul(value, Ops::in(i + 1));
	value = mint::word(fact[n - 1]).inv().v;
	for (int i = n - 1; i >= 0; --i) invfact[i] = value, value = Ops::mul(value, Ops::in(i));
}

template<class T> requires std::is_same_v<T, mint>
inline void factorials(T* fact, T* invfact, int n) {
	assert(0 <= n && unsigned(n) <= mint::mod());
	static_assert(sizeof(mint) == sizeof(Ops::U) && std::is_trivially_copyable_v<mint>);
	if (unsigned(n) == mint::mod()) {
		factorials(fact, invfact, n - 1);
		fact[n - 1] = -fact[n - 2];
		invfact[n - 1] = -invfact[n - 2];
		return;
	}
	factorials(reinterpret_cast<Ops::U*>(fact), reinterpret_cast<Ops::U*>(invfact), n);
}

}

#endif
