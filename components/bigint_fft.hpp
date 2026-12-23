#ifndef BIGINT_FFT_HPP
#define BIGINT_FFT_HPP

#include "convolution_mod_fft.hpp"
#include "fps_workspace.hpp"
#include <algorithm>
#include <bit>
#include "assert.hpp"
#include <cstdint>
#include <cstring>
#include <vector>

#if CP_GCC_LINUX64 && !defined(__FAST_MATH__) && __LDBL_MANT_DIG__ >= 64 && __DBL_MANT_DIG__ == 53
#pragma GCC push_options
_Pragma("GCC target(\"avx2,fma\")")
#pragma GCC optimize("O3", "no-fast-math", "fp-contract=off")
namespace bigint_detail::fft_product {
namespace kernel = convolution_mod_detail::mixed::fft;
using kernel::Buffer;
using kernel::Complex;
using kernel::Factors;
using kernel::Table;
using kernel::Vec;
using kernel::lanes;
using Words = std::vector<std::uint32_t>;

inline constexpr unsigned max_length = 1 << 19;
inline constexpr double rounding_bias = 0x1.8p52;
inline constexpr std::uint64_t coefficient_bound = (max_length + 1ULL) * 5000 * 5000;
static_assert(coefficient_bound * (320 * 0x1p-53) < 0.5);

inline void split(const Words &a, unsigned char *p, unsigned n) {
	int carry = 0;
	auto put = [&](unsigned x) {
		const int next = x >= 5000;
		const std::int16_t digit = int(x) + carry - 10000 * next;
		std::memcpy(p, &digit, 2);
		p += 2;
		carry = next;
	};
	unsigned i = 0;
	constexpr auto scale = 1ULL << 45, reciprocal = (scale + 9999) / 10000;
	static_assert((reciprocal * 10000 - scale) * 100000000 < scale);
	const auto factor = _mm_set1_epi32(int(reciprocal));
	for (; i + 4 <= a.size(); i += 4) {
		const unsigned u = a[i], v = a[i + 1], w = a[i + 2], z = a[i + 3];
		const auto pairs = _mm_setr_epi32(u % 100000000, u / 100000000 + v % 10000000 * 10,
			v / 10000000 + w % 1000000 * 100, w / 1000000 + z % 100000 * 1000);
		const auto even = _mm_mul_epu32(pairs, factor), odd = _mm_mul_epu32(_mm_srli_epi64(pairs, 32), factor);
		const auto high = _mm_blend_epi16(_mm_srli_epi64(even, 45), _mm_srli_epi64(odd, 13), 0xcc);
		const auto digits = _mm_add_epi32(pairs, _mm_mullo_epi32(high, _mm_set1_epi32(65536 - 10000)));
		const auto mask = _mm_cmpgt_epi16(digits, _mm_set1_epi16(4999));
		const auto centered = _mm_sub_epi16(digits, _mm_and_si128(mask, _mm_set1_epi16(10000)));
		const auto prev = _mm_insert_epi16(_mm_slli_si128(mask, 2), -carry, 0);
		_mm_storeu_si128(reinterpret_cast<__m128i *>(p), _mm_sub_epi16(centered, prev));
		p += 16;
		carry = _mm_extract_epi16(mask, 7) & 1;
		put(z / 100000);
	}
	unsigned weight = 1, rest = 0;
	for (; i < a.size(); ++i) {
		const auto x = std::uint64_t(a[i]) * weight + rest;
		put(x % 10000);
		put(x / 10000 % 10000);
		rest = x / 100000000;
		weight *= 10;
	}
	if (weight > 1) put(rest);
	const std::int16_t last = carry;
	std::memcpy(p, &last, 2);
	std::memset(p + 2, 0, 2 * (n - 1 - (9 * a.size() + 3) / 4));
}

inline Vec load_digits(const unsigned char *p) {
#if defined(__AVX512F__) && defined(__AVX512DQ__)
	return _mm512_cvtepi32_pd(_mm256_cvtepi16_epi32(_mm_loadu_si128(reinterpret_cast<const __m128i *>(p))));
#else
	return _mm256_cvtepi32_pd(_mm_cvtepi16_epi32(_mm_loadl_epi64(reinterpret_cast<const __m128i *>(p))));
#endif
}

template<unsigned blocks, bool full>
void start(const unsigned char *a, Buffer x, unsigned n, Factors roots, Vec k) {
	const unsigned step = n / blocks;
	for (unsigned j = 0; j < step; j += lanes) {
		auto part = [&](unsigned i) __attribute__((always_inline, target("avx2,fma"))) {
			const auto *p = a + 2 * (i + j);
			const auto u = load_digits(p);
			if constexpr (blocks == 4) return Complex{u, full ? load_digits(p + 2 * n) : Vec{}};
			else if constexpr (full) {
				const auto v = load_digits(p + n), w = load_digits(p + 3 * n);
				return Complex{u + (v - w) * k, load_digits(p + 2 * n) + (v + w) * k};
			} else {
				const auto v = load_digits(p + n) * k;
				return Complex{u + v, v};
			}
		};
		put4(x + 2 * j, 2 * step, forward({part(0), part(step), part(2 * step), part(3 * step)}, roots));
	}
}

inline void product(Buffer x, Buffer y, unsigned j, unsigned n, const Table &table) {
	if (n == 4096) return kernel::solve<4096>(x, y, j, table);
	if (n == 1024) return kernel::solve<1024>(x, y, j, table);
	if (n == 256) return kernel::solve<256>(x, y, j, table);
	const auto roots = table.at(j);
	forward_stage(x, n, roots);
	forward_stage(y, n, roots);
	for (unsigned i = 0; i < 4; ++i) {
		const unsigned offset = i * (n / 2);
		product(x + offset, y + offset, 4 * j + i, n / 4, table);
	}
	inverse_stage(x, n, roots);
}

template<unsigned blocks>
void transform(const unsigned char *a, const unsigned char *b, Buffer out, Buffer work, unsigned n, bool full, const Table &table) {
	constexpr unsigned halves = blocks / 4;
	const unsigned step = n / blocks;
	constexpr double diagonal = 0.7071067811865475244;
	for (unsigned i = 0; i < halves; ++i) {
		Buffer x = work + 2 * (n / halves) * i, y = work + 3 * n + 32;
		const auto roots = table.at(halves + i);
		const auto k = kernel::broadcast(i ? -diagonal : diagonal);
		if (full) start<blocks, true>(a, x, n, roots, k);
		else start<blocks, false>(a, x, n, roots, k);
		start<blocks, false>(b, y, n, roots, k);
		for (unsigned t = 0; t < 4; ++t) {
			const unsigned offset = 2 * step * t;
			product(x + offset, y + offset, blocks + 4 * i + t, step, table);
		}
		inverse_stage(x, n / halves, roots);
	}
	const auto scale = kernel::broadcast(1. / n), bias = kernel::broadcast(rounding_bias);
	if constexpr (blocks == 8) {
		const auto k = kernel::broadcast(diagonal / n);
		for (unsigned j = 0; j < n / 2; j += lanes) {
			const auto x = get(work + 2 * j), y = get(work + n + 2 * j);
			const auto u = x + y, v = x - y;
			(out + j).store(u.r * scale + bias);
			(out + j + n).store(u.i * scale + bias);
			(out + j + n / 2).store((v.r + v.i) * k + bias);
			(out + j + n + n / 2).store((v.i - v.r) * k + bias);
		}
	} else {
		for (unsigned j = 0; j < n; j += lanes) {
			const auto x = get(work + 2 * j);
			(out + j).store(x.r * scale + bias);
			(out + j + n).store(x.i * scale + bias);
		}
	}
}

inline Words collect(Buffer out, unsigned size) {
	Words result(size);
	constexpr std::uint64_t bias = 2000000000, radix = 100000000;
	static_assert(coefficient_bound * 10001 <= bias * (radix - 1));
	static_assert(2 * bias * radix < UINT64_MAX);
	std::uint64_t carry = bias;
	auto pair = [&]() __attribute__((always_inline, target("avx2,fma"))) {
		std::uint64_t d[2];
		std::memcpy(d, out.words, sizeof d);
		out = out + 2;
		constexpr auto offset = std::bit_cast<std::uint64_t>(rounding_bias);
		const auto value = d[0] - offset + (d[1] - offset) * 10000 + carry + bias * (radix - 1);
		carry = value / radix;
		return std::uint32_t(value % radix);
	};
	auto *p = result.data();
	for (; size >= 8; size -= 8, p += 8) {
		unsigned a[9];
#pragma GCC unroll 9
		for (int j = 0; j < 9; ++j) a[j] = pair();
		unsigned d = 1;
#pragma GCC unroll 8
		for (int j = 0; j < 8; ++j) {
			p[j] = a[j] / d + a[j + 1] % (10 * d) * (100000000 / d);
			d *= 10;
		}
	}
	if (size) {
		auto x = pair();
		for (unsigned j = 0, d = 1; j < size; ++j, d *= 10) {
			const auto y = pair();
			p[j] = x / d + y % (10 * d) * (100000000 / d);
			x = y;
		}
	}
	while (!result.empty() && !result.back()) result.pop_back();
	return result;
}

inline Words multiply(const Words &a, const Words &b) {
	assert(a.size() >= b.size() && !b.empty());
	static const Table table;
	const unsigned left = (a.size() * 9 + 3) / 4 + 1, right = (b.size() * 9 + 3) / 4 + 1;
	const unsigned n = std::max(2048u, std::bit_ceil((left + right) / 2));
	assert(n <= max_length);
	const bool odd = std::countr_zero(n) % 2;
	auto storage = fps_detail::allocate_fps_words((odd ? 8 : 10) * n + 64);
	const Buffer work{storage.get()}, out = work + 2 * n;
	auto *x = reinterpret_cast<unsigned char *>(out.words), *y = x + 4 * n;
	split(a, x, left > n ? 2 * n : n);
	split(b, y, n);
	if (odd) transform<8>(x, y, out, work, n, left > n, table);
	else transform<4>(x, y, out, work, n, left > n, table);
	return collect(out, a.size() + b.size());
}
}
#pragma GCC pop_options
#endif

namespace bigint_detail::fft_product {
inline std::vector<std::uint32_t> try_multiply(const std::vector<std::uint32_t> &a, const std::vector<std::uint32_t> &b) {
#if CP_GCC_LINUX64 && !defined(__FAST_MATH__) && __LDBL_MANT_DIG__ >= 64 && __DBL_MANT_DIG__ == 53
	const auto &large = a.size() < b.size() ? b : a;
	const auto &small = a.size() < b.size() ? a : b;
	if (large.size() < 16 * small.size() && a.size() + b.size() <= (8 * max_length - 16) / 9 &&
		__builtin_cpu_supports("avx2") && __builtin_cpu_supports("fma") && _MM_GET_ROUNDING_MODE() == _MM_ROUND_NEAREST)
		return multiply(large, small);
#else
	(void)a;
	(void)b;
#endif
	return {};
}
}
#endif
