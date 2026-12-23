#ifndef BITWISE_CONVOLUTION_MODULAR_HPP
#define BITWISE_CONVOLUTION_MODULAR_HPP

#include <algorithm>
#include <bit>
#include "assert.hpp"
#include <cstddef>
#include <vector>
#include <type_traits>
#include "mint_arithmetic.hpp"

#if defined(__GNUC__) && !defined(__clang__) && (defined(__x86_64__) || defined(__i386__))
#pragma GCC push_options
#pragma GCC optimize("O3")
#endif

namespace bitwise_convolution_detail {
struct Modular : mint_detail::Ops {
	static_assert(sizeof(mint) == sizeof(U) && std::is_trivially_copyable_v<mint>);
#if defined(__x86_64__) || defined(__i386__)
	using mint_detail::Ops::load8;
	using mint_detail::Ops::store8;
	__attribute__((target("avx2"))) static I8 load8(const mint *a) {
		return mint_detail::Ops::load8(reinterpret_cast<const U *>(a));
	}
	__attribute__((target("avx2"))) static void store8(mint *a, I8 value) {
		mint_detail::Ops::store8(reinterpret_cast<U *>(a), value);
	}
	template <int kind, bool inverse>
	__attribute__((target("avx2"))) static void pair(I8 &x, I8 &y) {
		if constexpr (kind == 2) {
			I8 old = x;
			x = add8(x, y), y = sub8(old, y);
		} else if constexpr (kind == 0) x = inverse ? sub8(x, y) : add8(x, y);
		else y = inverse ? sub8(y, x) : add8(y, x);
	}
	template <int kind, bool inverse, int mask>
	__attribute__((target("avx2"))) static I8 lanes(I8 x, I8 y) {
		if constexpr (kind == 2) return _mm256_blend_epi32(add8(x, y), sub8(y, x), mask);
		else return _mm256_blend_epi32(x, inverse ? sub8(x, y) : add8(x, y), mask);
	}
	template <int kind, bool inverse, class T>
	__attribute__((target("avx2"))) static void layers(T *a, std::size_t start, std::size_t n, std::size_t half) {
		for (; half < n / 4; half *= 8)
			for (std::size_t block = start; block < start + n; block += 8 * half)
				for (std::size_t i = block; i < block + half; i += 8) {
					I8 x[8];
#pragma GCC unroll 8
					for (int j = 0; j < 8; ++j) x[j] = load8(a + i + j * half);
#pragma GCC unroll 3
					for (int h = 1; h <= 4; h *= 2)
#pragma GCC unroll 8
						for (int j = 0; j < 8; ++j) if (!(j & h)) pair<kind, inverse>(x[j], x[j + h]);
#pragma GCC unroll 8
					for (int j = 0; j < 8; ++j) store8(a + i + j * half, x[j]);
				}
		for (; half < n / 2; half *= 4)
			for (std::size_t block = start; block < start + n; block += 4 * half)
				for (std::size_t i = block; i < block + half; i += 8) {
					I8 x = load8(a + i), y = load8(a + i + half), z = load8(a + i + 2 * half), w = load8(a + i + 3 * half);
					pair<kind, inverse>(x, y), pair<kind, inverse>(z, w);
					pair<kind, inverse>(x, z), pair<kind, inverse>(y, w);
					store8(a + i, x), store8(a + i + half, y), store8(a + i + 2 * half, z), store8(a + i + 3 * half, w);
				}
		if (half < n)
			for (std::size_t i = start; i < start + half; i += 8) {
				I8 x = load8(a + i), y = load8(a + i + half);
				pair<kind, inverse>(x, y);
				store8(a + i, x), store8(a + i + half, y);
			}
	}
	template <int kind, bool inverse>
	__attribute__((target("avx2"))) static void transform(mint *a, std::size_t n) {
		constexpr std::size_t block = 1024;
		for (std::size_t start = 0; start < n; start += block) {
			std::size_t size = std::min(block, n - start);
			for (std::size_t i = start; i < start + size; i += 8) {
				I8 x = load8(a + i);
				x = lanes<kind, inverse, kind == 0 ? 0x55 : 0xaa>(x, _mm256_shuffle_epi32(x, 0xb1));
				x = lanes<kind, inverse, kind == 0 ? 0x33 : 0xcc>(x, _mm256_shuffle_epi32(x, 0x4e));
				x = lanes<kind, inverse, kind == 0 ? 0x0f : 0xf0>(x, _mm256_permute2x128_si256(x, x, 1));
				store8(a + i, x);
			}
			layers<kind, inverse>(a, start, size, 8);
		}
		if (n > block) layers<kind, inverse>(a, 0, n, block);
	}
	template <U offset>
	__attribute__((target("avx2"))) static void unreduced_pair(I8 &x, I8 &y) {
		I8 sum = _mm256_add_epi32(x, y);
		y = _mm256_add_epi32(_mm256_sub_epi32(x, y), _mm256_set1_epi32(offset));
		x = sum;
	}
	template <bool raw, class T>
	__attribute__((target("avx2"))) static void xor_tiles(T *a, std::size_t n) {
		for (std::size_t i = 0; i < n; i += 64) {
			I8 x[8], t[8];
#pragma GCC unroll 8
			for (int j = 0; j < 8; ++j) x[j] = load8(a + i + 8 * j);
#pragma GCC unroll 4
			for (int j = 0; j < 8; j += 2) {
				if constexpr (raw) unreduced_pair<mod>(x[j], x[j + 1]);
				else pair<2, false>(x[j], x[j + 1]);
			}
#pragma GCC unroll 2
			for (int h = 2; h <= 4; h *= 2)
#pragma GCC unroll 8
				for (int j = 0; j < 8; ++j) if (!(j & h)) pair<2, false>(x[j], x[j + h]);
#pragma GCC unroll 4
			for (int j = 0; j < 8; j += 2) {
				t[j] = _mm256_unpacklo_epi32(x[j], x[j + 1]);
				t[j + 1] = _mm256_unpackhi_epi32(x[j], x[j + 1]);
			}
#pragma GCC unroll 2
			for (int j = 0; j < 8; j += 4) {
				x[j] = _mm256_unpacklo_epi64(t[j], t[j + 2]);
				x[j + 1] = _mm256_unpackhi_epi64(t[j], t[j + 2]);
				x[j + 2] = _mm256_unpacklo_epi64(t[j + 1], t[j + 3]);
				x[j + 3] = _mm256_unpackhi_epi64(t[j + 1], t[j + 3]);
			}
#pragma GCC unroll 4
			for (int j = 0; j < 4; ++j) {
				store8(a + i + 8 * j, _mm256_permute2x128_si256(x[j], x[j + 4], 0x20));
				store8(a + i + 8 * j + 32, _mm256_permute2x128_si256(x[j], x[j + 4], 0x31));
			}
		}
	}
	template <bool inverse, class T>
	__attribute__((target("avx2"))) static void xor_quarter(T *a, std::size_t n) {
		constexpr bool raw = !std::is_same_v<T, mint>;
		const std::size_t block = std::min<std::size_t>(n, 4096);
		if constexpr (inverse) layers<2, false>(a, 0, n, block);
		for (std::size_t i = 0; i < n; i += block) {
			xor_tiles<raw && !inverse>(a + i, block);
			layers<2, false>(a + i, 0, block, 8);
			if constexpr (raw && inverse) {
				for (std::size_t j = i; j < i + block; j += 8) {
					I8 x = load8(a + j);
					store8(a + j, _mm256_min_epu32(x, _mm256_sub_epi32(x, _mm256_set1_epi32(mod))));
				}
			}
		}
		if constexpr (!inverse) layers<2, false>(a, 0, n, block);
	}
	template <bool lazy>
	__attribute__((target("avx2"))) static void xor_four(I8 *x) {
		pair<2, false>(x[0], x[1]);
		pair<2, false>(x[2], x[3]);
#pragma GCC unroll 2
		for (int j = 0; j < 2; ++j) {
			if constexpr (lazy) unreduced_pair<twice>(x[j], x[j + 2]);
			else pair<2, false>(x[j], x[j + 2]);
		}
	}
	template <class T>
	__attribute__((target("avx2"))) static void xor_product(T *a, T *b, std::size_t m, U scale) {
		const I8 r = _mm256_set1_epi32(scale), q = _mm256_set1_epi32(quotient(scale));
		for (std::size_t i = 0; i < m; i += 8) {
			I8 x[4], y[4];
#pragma GCC unroll 4
			for (int j = 0; j < 4; ++j) x[j] = load8(a + i + j * m);
			xor_four<true>(x);
#pragma GCC unroll 4
			for (int j = 0; j < 4; ++j) x[j] = fixed_mul8(x[j], r, q);
#pragma GCC unroll 4
			for (int j = 0; j < 4; ++j) y[j] = load8(b + i + j * m);
			xor_four<false>(y);
#pragma GCC unroll 4
			for (int j = 0; j < 4; ++j) x[j] = mul8(x[j], y[j]);
			xor_four<false>(x);
#pragma GCC unroll 4
			for (int j = 0; j < 4; ++j) store8(a + i + j * m, x[j]);
		}
	}
	template <class T>
	__attribute__((target("avx2"))) static void xor_multiply(T *a, T *b, std::size_t n) {
		assert(n >= 256 && n <= (1u << 23) && std::has_single_bit(n));
		const std::size_t m = n / 4;
		for (std::size_t i = 0; i < 4; ++i) xor_quarter<false>(a + i * m, m);
		for (std::size_t i = 0; i < 4; ++i) xor_quarter<false>(b + i * m, m);
		const int lg = std::countr_zero(n);
		U scale;
		if constexpr (std::is_same_v<T, mint>) scale = mod - ((mod - 1) >> lg);
		else scale = 1u << (32 - lg);
		xor_product(a, b, m, scale);
		for (std::size_t i = 0; i < 4; ++i) xor_quarter<true>(a + i * m, m);
	}
	template <int kind>
	__attribute__((target("avx2"))) static void multiply(std::vector<mint> &a, std::vector<mint> &b) {
		std::size_t n = a.size();
		auto *x = a.data(), *y = b.data();
		if constexpr (kind == 2) {
			if (n >= 256 && n <= (1u << 23)) return xor_multiply(x, y, n);
		}
		transform<kind, false>(x, n), transform<kind, false>(y, n);
		I8 factor{};
		if constexpr (kind == 2) factor = _mm256_set1_epi32(mint(n).inv().v);
		for (std::size_t i = 0; i < n; i += 8) {
			I8 value = mul8(load8(x + i), load8(y + i));
			if constexpr (kind == 2) value = mul8(value, factor);
			store8(x + i, value);
		}
		transform<kind, true>(x, n);
	}
#endif
};
}

#if defined(__GNUC__) && !defined(__clang__) && (defined(__x86_64__) || defined(__i386__))
#pragma GCC pop_options
#endif

#endif
