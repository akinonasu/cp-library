#ifndef CONVOLUTION_MOD_MIXED_HPP
#define CONVOLUTION_MOD_MIXED_HPP

#include "convolution_mod_fft.hpp"
#include "ntt_mod_blocked.hpp"

#if CP_GCC_LINUX64
#include <immintrin.h>
#pragma GCC push_options
_Pragma("GCC target(\"avx2\")")
#pragma GCC optimize("O3")
namespace ntt_mod_detail {
template <std::uint32_t P, std::uint32_t Root>
void Blocked<P, Root>::multiply_halves(Word *out, Word *work, const Word *a, const Word *b) const {
	const std::size_t h = n_ / 8;
	assert(n_ >= 256 && !(std::countr_zero(n_) & 1));
	auto init = [&](const Word *src, Word *dst, bool negative) __attribute__((target("avx2"))) {
		const Factor x = entry(roots_, negative), y = entry(roots_, 2 * negative), z = entry(roots_, 2 * negative + 1);
		const Vec p = broadcast(P);
		for (std::size_t j = 0; j < h; j += 8) {
			const Vec u = add(load(src + j), p), v = add(load(src + j + h), p);
			const Vec f2 = add(load(src + j + 2 * h), p), f3 = add(load(src + j + 3 * h), p);
			const Vec c = negative ? times(f2, x) : f2, d = negative ? times(f3, x) : f3;
			const Vec ac = low(add(u, c)), amc = low(diff(u, c));
			const Vec bd = negative ? times(add(v, d), y) : low(add(v, d)), bmd = times(diff(v, d), z);
			store(dst + j, add(ac, bd)); store(dst + j + h, diff(ac, bd));
			store(dst + j + 2 * h, add(amc, bmd)); store(dst + j + 3 * h, diff(amc, bmd));
		}
	};
	for (int k = 0; k < 2; ++k) {
		Word *v = out + k * 4 * h;
		init(b, work, k);
		init(a, v, k);
		for (int j = 0; j < 4; ++j) {
			visit<false>(work + h * j, nullptr, h / 8, 4 * k + j);
			visit<true>(v + h * j, work + h * j, h / 8, 4 * k + j);
		}
		stage<true>(reinterpret_cast<Vec *>(v), h / 8, inverse_, k);
	}
	const Factor scale(product(power<P>(n_ / 8, P - 2), radix));
	for (std::size_t i = 0; i < 4 * h; i += 8) {
		const auto x = load(out + i), y = load(out + i + 4 * h);
		store(out + i, times(add(x, y), scale));
		store(out + i + 4 * h, times(diff(x, y), scale));
	}
}
}
#pragma GCC pop_options

#pragma GCC push_options
_Pragma("GCC target(\"avx2,fma\")")
#pragma GCC optimize("O3", "no-fast-math", "fp-contract=off")
namespace convolution_mod_detail::mixed {
using Word = unsigned;
constexpr Word prime = 1010565121, mod = 1000000007;
constexpr double norm_product_squared_limit = 2.16e45, residual_limit = 9e7;
static_assert(175 * 0x1p-53 * 4.65e22 + residual_limit + 1 < prime);
static_assert(1ULL * (prime - mod) * (mod / 2 + 1) + 2 * prime < (1ULL << 53));
using Vec = __m256i;
using Doubles = __m256d;
inline Doubles real(double x) { return _mm256_set1_pd(x); }
inline Vec integer(int x) { return _mm256_set1_epi32(x); }
inline Doubles nearest(Doubles x) { return _mm256_round_pd(x, _MM_FROUND_TO_NEAREST_INT | _MM_FROUND_NO_EXC); }

inline Vec half(Vec x) {
	return _mm256_srli_epi32(
		_mm256_add_epi32(x, _mm256_and_si256(_mm256_sub_epi32(integer(0), _mm256_and_si256(x, integer(1))), integer(mod))),
		1);
}
inline __m128i restore(Doubles x, __m128i low, Doubles &error) {
	Doubles r = _mm256_cvtepi32_pd(low);
	Doubles diff = x - r;
	Doubles q = nearest(diff * real(1. / prime));
	auto residual = _mm256_fnmadd_pd(q, real(prime), x) - r;
	error = _mm256_max_pd(error, _mm256_andnot_pd(real(-0.), residual));
	Doubles t = _mm256_fnmadd_pd(nearest(q * real(1. / mod)), real(mod), q);
	Doubles value = _mm256_fmadd_pd(t, real(prime - mod), r);
	return _mm256_cvtpd_epi32(_mm256_fnmadd_pd(nearest(value * real(1. / mod)), real(mod), value));
}

template <bool twice> bool combine(Word *a, fft::Buffer approx, std::size_t n) {
	Doubles error = real(0);
	for (std::size_t i = 0; i < n; i += 8) {
		auto x = restore((approx + i).load(), _mm_load_si128(reinterpret_cast<const __m128i *>(a + i)), error);
		auto y = restore((approx + i + 4).load(), _mm_load_si128(reinterpret_cast<const __m128i *>(a + i + 4)), error);
		Vec z = _mm256_set_m128i(y, x);
		z = _mm256_min_epu32(z, _mm256_add_epi32(z, integer(mod)));
		if constexpr (twice) z = half(z);
		_mm256_store_si256(reinterpret_cast<Vec *>(a + i), z);
	}
	return !_mm256_movemask_pd(_mm256_cmp_pd(error, real(residual_limit), _CMP_GE_OQ));
}

template <bool twice> double center(Word *a, std::size_t n) {
	Doubles sum = real(0);
	for (std::size_t i = 0; i < n; i += 8) {
		Vec x = _mm256_load_si256(reinterpret_cast<const Vec *>(a + i));
		if constexpr (twice) {
			x = _mm256_add_epi32(x, x);
			x = _mm256_min_epu32(x, _mm256_sub_epi32(x, integer(mod)));
		}
		Vec z = _mm256_sub_epi32(x, _mm256_and_si256(_mm256_cmpgt_epi32(x, integer(mod / 2)), integer(mod)));
		_mm256_store_si256(reinterpret_cast<Vec *>(a + i), z);
		Doubles l = _mm256_cvtepi32_pd(_mm256_castsi256_si128(z)), h = _mm256_cvtepi32_pd(_mm256_extracti128_si256(z, 1));
		sum = _mm256_fmadd_pd(l, l, sum) + h * h;
	}
	return sum[0] + sum[1] + sum[2] + sum[3];
}

template <bool twice> void undo(Word *a, std::size_t n) {
	for (std::size_t i = 0; i < n; i += 8) {
		Vec x = _mm256_load_si256(reinterpret_cast<const Vec *>(a + i));
		x = _mm256_min_epu32(x, _mm256_add_epi32(x, integer(mod)));
		if constexpr (twice) x = half(x);
		_mm256_store_si256(reinterpret_cast<Vec *>(a + i), x);
	}
}

template <bool twice> bool run(Word *left, Word *right, Word *out, Word *scratch, std::size_t n) {
	const double x = center<twice>(left, n), y = center<false>(right, n);
	if (x * y <= norm_product_squared_limit) {
		fft::approximate(left, right, {scratch}, {out}, n);
		auto *b = out + 2 * n + 16;
		ntt_mod_detail::Blocked<prime, 7> t(2 * n, b + n + 16);
		t.multiply_halves(out, b, left, right);
		if (combine<twice>(out, {scratch}, 2 * n)) return true;
	}
	undo<twice>(left, n);
	undo<false>(right, n);
	return false;
}
}
#pragma GCC pop_options
namespace convolution_mod_detail::mixed {
struct Product {
	static bool enabled(std::size_t n) {
#if defined(__FAST_MATH__) || __LDBL_MANT_DIG__ < 64 || __DBL_MANT_DIG__ != 53
		(void)n;
		return false;
#else
		return n >= (1u << 15) && n <= (1u << 19) && (std::countr_zero(n) & 1) && __builtin_cpu_supports("fma");
#endif
	}
	static bool multiply(Word *left, Word *right, Word *out, Word *scratch, std::size_t n) {
		if (_MM_GET_ROUNDING_MODE() != _MM_ROUND_NEAREST) return false;
		bool twice = true;
		for (int i = 0; i < 4; ++i) twice &= left[i] > mod / 3 && left[i] < 2 * mod / 3;
		return twice ? run<true>(left, right, out, scratch, n) : run<false>(left, right, out, scratch, n);
	}
};
}
#endif
#endif
