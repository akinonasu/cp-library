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
#if defined(__AVX512F__) && defined(__AVX512DQ__)
template <std::uint32_t P, std::uint32_t Root> struct Blocked<P, Root>::Wide {
	using Vec = __m512i;
	static Vec broadcast(Word x) { return _mm512_set1_epi32(x); }
	static Vec add(Vec x, Vec y) { return _mm512_add_epi32(x, y); }
	static Vec diff(Vec x, Vec y) { return _mm512_sub_epi32(add(x, broadcast(2 * P)), y); }
	static Vec reduce(Vec x, Word bound) { return _mm512_min_epu32(x, _mm512_sub_epi32(x, broadcast(bound))); }
	static Vec low(Vec x) { return reduce(x, 2 * P); }
	static Vec load(const Word *p) { return _mm512_load_si512(reinterpret_cast<const Vec *>(p)); }
	static void store(Word *p, Vec x) { _mm512_store_si512(reinterpret_cast<Vec *>(p), x); }
	struct Factor {
		Vec w, q;
		Factor(Word x, Word y) : w(broadcast(x)), q(broadcast(y)) {}
	};
	static Vec times(Vec x, const Factor &f) {
		auto even = _mm512_mul_epu32(x, f.q);
		auto odd = _mm512_mul_epu32(_mm512_srli_epi64(x, 32), f.q);
		auto q = _mm512_mask_blend_epi32(0xaaaa, _mm512_srli_epi64(even, 32), odd);
		return _mm512_sub_epi32(_mm512_mullo_epi32(x, f.w), _mm512_mullo_epi32(q, broadcast(P)));
	}

	static Factor entry(const Word *r, std::size_t k) { return Factor(r[slot(k)], r[slot(k) + 8]); }
};
#endif

template <std::uint32_t P, std::uint32_t Root>
void Blocked<P, Root>::multiply_halves(Word *out, Word *work, const Word *a, const Word *b) const {
	const std::size_t h = n_ / 8;
	assert(n_ >= 256 && !(std::countr_zero(n_) & 1));
#if defined(__AVX512F__) && defined(__AVX512DQ__)
	using Ops = Wide;
#else
	using Ops = Blocked;
#endif
	constexpr auto lanes = sizeof(typename Ops::Vec) / sizeof(Word);
	auto init = [&](const Word *src, Word *dst, bool negative) __attribute__((target("avx2"))) {
		const auto x = Ops::entry(roots_, negative), y = Ops::entry(roots_, 2 * negative),
				   z = Ops::entry(roots_, 2 * negative + 1);
		const auto p = Ops::broadcast(P);
		for (std::size_t j = 0; j < h; j += lanes) {
			const auto u = Ops::add(Ops::load(src + j), p), v = Ops::add(Ops::load(src + j + h), p);
			const auto f2 = Ops::add(Ops::load(src + j + 2 * h), p), f3 = Ops::add(Ops::load(src + j + 3 * h), p);
			const auto c = negative ? Ops::times(f2, x) : f2, d = negative ? Ops::times(f3, x) : f3;
			const auto ac = Ops::low(Ops::add(u, c)), amc = Ops::low(Ops::diff(u, c));
			const auto bd = negative ? Ops::times(Ops::add(v, d), y) : Ops::low(Ops::add(v, d)),
					   bmd = Ops::times(Ops::diff(v, d), z);
			Ops::store(dst + j, Ops::add(ac, bd));
			Ops::store(dst + j + h, Ops::diff(ac, bd));
			Ops::store(dst + j + 2 * h, Ops::add(amc, bmd));
			Ops::store(dst + j + 3 * h, Ops::diff(amc, bmd));
		}
	};
	for (int k = 0; k < 2; ++k) {
		Word *v = out + k * 4 * h;
		init(b, work, k);
		init(a, v, k);
		for (int j = 0; j < 4; ++j) {
			visit<false, false, Ops>(work + h * j, nullptr, h / 8, 4 * k + j);
			visit<true, false, Ops>(v + h * j, work + h * j, h / 8, 4 * k + j);
		}
		stage<true, Ops>(reinterpret_cast<typename Ops::Vec *>(v), h / lanes, inverse_, k);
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
static_assert(1ULL * (prime - mod) * (mod / 2 + 1) + (2ULL * prime << 19) < (1ULL << 53));
using Vec = __m256i;
using Doubles = fft::Vec;
inline Doubles real(double x) { return fft::broadcast(x); }
inline Vec integer(int x) { return _mm256_set1_epi32(x); }
inline Doubles nearest(Doubles x) {
#if defined(__AVX512F__) && defined(__AVX512DQ__)
	return _mm512_roundscale_pd(x, _MM_FROUND_TO_NEAREST_INT | _MM_FROUND_NO_EXC);
#else
	return _mm256_round_pd(x, _MM_FROUND_TO_NEAREST_INT | _MM_FROUND_NO_EXC);
#endif
}

inline Vec half(Vec x) {
	return _mm256_srli_epi32(
		_mm256_add_epi32(x,
						 _mm256_and_si256(_mm256_sub_epi32(integer(0), _mm256_and_si256(x, integer(1))), integer(mod))),
		1);
}
#if defined(__AVX512F__) && defined(__AVX512DQ__)
inline __m256i restore(Doubles x, __m256i low, Doubles &error, Doubles scale) {
	Doubles r = _mm512_cvtepi32_pd(low) * scale;
	Doubles diff = x - r;
	Doubles q = nearest(diff * real(1. / prime));
	auto residual = _mm512_fnmadd_pd(q, real(prime), x) - r;
	error = _mm512_max_pd(error, _mm512_andnot_pd(real(-0.), residual));
	Doubles t = _mm512_fnmadd_pd(nearest(q * real(1. / mod)), real(mod), q);
	Doubles value = _mm512_fmadd_pd(t, real(prime - mod), r);
	return _mm512_cvtpd_epi32(_mm512_fnmadd_pd(nearest(value * real(1. / mod)), real(mod), value));
}
#else
inline __m128i restore(Doubles x, __m128i low, Doubles &error, Doubles scale) {
	Doubles r = _mm256_cvtepi32_pd(low) * scale;
	Doubles diff = x - r;
	Doubles q = nearest(diff * real(1. / prime));
	auto residual = _mm256_fnmadd_pd(q, real(prime), x) - r;
	error = _mm256_max_pd(error, _mm256_andnot_pd(real(-0.), residual));
	Doubles t = _mm256_fnmadd_pd(nearest(q * real(1. / mod)), real(mod), q);
	Doubles value = _mm256_fmadd_pd(t, real(prime - mod), r);
	return _mm256_cvtpd_epi32(_mm256_fnmadd_pd(nearest(value * real(1. / mod)), real(mod), value));
}
#endif

template <bool twice> bool combine(Word *a, fft::Buffer approx, std::size_t n) {
	Doubles error = real(0), scale = real(0x1p34 / n);
	auto save = [&](std::size_t i, Vec z) __attribute__((target("avx2,fma"))) {
		z = _mm256_min_epu32(z, _mm256_add_epi32(z, integer(mod)));
		if constexpr (twice) z = half(z);
		_mm256_store_si256(reinterpret_cast<Vec *>(a + i), z);
	};
	auto residues = [&](std::size_t i, Vec &lo, Vec &hi) __attribute__((target("avx2,fma"))) {
		auto x = _mm256_load_si256(reinterpret_cast<const Vec *>(a + i));
		auto y = _mm256_load_si256(reinterpret_cast<const Vec *>(a + i + n));
		lo = _mm256_sub_epi32(_mm256_add_epi32(x, y), integer(2 * prime));
		hi = _mm256_sub_epi32(x, y);
	};
#if defined(__AVX512F__) && defined(__AVX512DQ__)
	auto emit = [&](std::size_t i, Doubles x, Doubles y) {
		Vec lo, hi;
		residues(i, lo, hi);
		save(i, restore(x, lo, error, scale));
		save(i + n, restore(y, hi, error, scale));
	};
	const auto s = real(1. / n), t = real(0.7071067811865475244 / n);
	for (std::size_t i = 0; i < n / 2; i += 8) {
		auto x = fft::get(approx + 2 * i), y = fft::get(approx + n + 2 * i), u = x + y, v = x - y;
		emit(i, u.r * s, u.i * s);
		emit(i + n / 2, (v.r + v.i) * t, (v.i - v.r) * t);
	}
	return !_mm512_cmp_pd_mask(error, real(residual_limit), _CMP_GE_OQ);
#else
	auto emit = [&](std::size_t i, Vec r) __attribute__((target("avx2,fma"))) {
		auto x = restore((approx + i).load(), _mm256_castsi256_si128(r), error, scale);
		auto y = restore((approx + i + 4).load(), _mm256_extracti128_si256(r, 1), error, scale);
		save(i, _mm256_set_m128i(y, x));
	};
	for (std::size_t i = 0; i < n; i += 8) {
		Vec lo, hi;
		residues(i, lo, hi);
		emit(i, lo);
		emit(i + n, hi);
	}
	return !_mm256_movemask_pd(_mm256_cmp_pd(error, real(residual_limit), _CMP_GE_OQ));
#endif
}

#if defined(__AVX512F__) && defined(__AVX512DQ__)
template <bool twice> double center(Word *a, std::size_t n) {
	__m512d sum = _mm512_setzero_pd();
	for (std::size_t i = 0; i < n; i += 16) {
		auto x = _mm512_load_si512(a + i);
		if constexpr (twice) {
			x = _mm512_add_epi32(x, x);
			x = _mm512_min_epu32(x, _mm512_sub_epi32(x, _mm512_set1_epi32(mod)));
		}
		auto z =
			_mm512_mask_sub_epi32(x, _mm512_cmpgt_epi32_mask(x, _mm512_set1_epi32(mod / 2)), x, _mm512_set1_epi32(mod));
		_mm512_store_si512(a + i, z);
		auto l = _mm512_cvtepi32_pd(_mm512_castsi512_si256(z)), h = _mm512_cvtepi32_pd(_mm512_extracti64x4_epi64(z, 1));
		sum = _mm512_fmadd_pd(l, l, sum) + h * h;
	}
	return _mm512_reduce_add_pd(sum);
}
#else
template <bool twice> double center(Word *a, std::size_t n) {
	Doubles sum = real(0), sum2 = real(0);
	for (std::size_t i = 0; i < n; i += 8) {
		Vec x = _mm256_load_si256(reinterpret_cast<const Vec *>(a + i));
		if constexpr (twice) {
			x = _mm256_add_epi32(x, x);
			x = _mm256_min_epu32(x, _mm256_sub_epi32(x, integer(mod)));
		}
		Vec z = _mm256_sub_epi32(x, _mm256_and_si256(_mm256_cmpgt_epi32(x, integer(mod / 2)), integer(mod)));
		_mm256_store_si256(reinterpret_cast<Vec *>(a + i), z);
		Doubles l = _mm256_cvtepi32_pd(_mm256_castsi256_si128(z)),
				h = _mm256_cvtepi32_pd(_mm256_extracti128_si256(z, 1));
		sum = _mm256_fmadd_pd(l, l, sum);
		sum2 = _mm256_fmadd_pd(h, h, sum2);
	}
	sum += sum2;
	return sum[0] + sum[1] + sum[2] + sum[3];
}
#endif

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
#if defined(__AVX512F__) && defined(__AVX512DQ__)
		fft::approximate(left, right, {out}, {scratch}, n);
#else
		fft::approximate(left, right, {scratch}, {out}, n);
#endif
		auto *b = out + 2 * n + 16;
		ntt_mod_detail::Blocked<prime, 7> t(2 * n, b + n + 16);
		t.multiply_halves(out, b, left, right);
		if (combine<twice>(out, {scratch}, n)) return true;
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
