#ifndef SUBSET_CONVOLUTION_INTERPOLATION_HPP
#define SUBSET_CONVOLUTION_INTERPOLATION_HPP

#include "compiler_features.hpp"
#include "fps_workspace.hpp"
#include <algorithm>
#include <array>
#include <bit>
#include <cstdint>
#include <cstring>
#include <type_traits>
#include <vector>

#if CP_GCC_LINUX64
#include <immintrin.h>
namespace mint_detail { struct Mint; }

#pragma GCC push_options
_Pragma("GCC target(\"avx2\")")
#pragma GCC optimize("O3")

namespace subset_convolution_detail::interpolation {
using Word = std::uint32_t;
using Wide = std::uint64_t;
using Vec = __m256i;
inline constexpr Word p = 998244353;
static_assert(8 * __uint128_t(p) * p + (Wide(1) << 32) * p <= ~Wide(0));
inline constexpr Word radix = (Wide(1) << 32) % p;
inline constexpr Word r2 = Wide(radix) * radix % p;
inline Vec splat(Word a) { return _mm256_set1_epi32(a); }
inline Vec low(Vec a, Word q = p) { return _mm256_min_epu32(a, _mm256_sub_epi32(a, splat(q))); }
inline Vec subtract(Vec a, Vec b) {
	Vec d = _mm256_sub_epi32(a, b);
	return _mm256_min_epu32(d, _mm256_add_epi32(d, splat(p)));
}

inline Vec adjust(Vec z) {
	return _mm256_add_epi64(z, _mm256_mul_epu32(_mm256_mul_epu32(z, splat(p - 2)), splat(p)));
}
inline Vec reduce_pair(Vec even, Vec odd) {
	return _mm256_blend_epi32(_mm256_srli_epi64(adjust(even), 32), adjust(odd), 0xaa);
}

inline Vec scale(Vec a, Word factor) {
	const Vec w = splat(factor);
	return low(reduce_pair(_mm256_mul_epu32(a, w), _mm256_mul_epu32(_mm256_srli_epi64(a, 32), w)));
}

inline Vec combine(Vec x0, Vec x1, Vec x2, Vec x3) {
	const Vec a = _mm256_add_epi64(x0, _mm256_slli_si256(x1, 8));
	const Vec b = _mm256_add_epi64(x2, _mm256_slli_si256(x3, 8));
	return _mm256_add_epi64(a, _mm256_permute2x128_si256(b, b, 0x08));
}
inline Vec local(Vec a, Vec b) {
	const Vec ax = _mm256_srli_epi64(a, 32), bx = _mm256_srli_epi64(b, 32);
	Vec even[4], odd[4];
#pragma GCC unroll 4
	for (int i = 0; i < 4; ++i) {
		const Vec c = _mm256_permute4x64_epi64(b, 0x55 * i);
		const Vec d = _mm256_permute4x64_epi64(bx, 0x55 * i);
		even[i] = _mm256_mul_epu32(a, c);
		odd[i] = _mm256_add_epi64(_mm256_mul_epu32(ax, c), _mm256_mul_epu32(a, d));
	}
	const Vec e = combine(even[0], even[1], even[2], even[3]);
	const Vec o = combine(odd[0], odd[1], odd[2], odd[3]);
	return low(low(reduce_pair(e, o), 2 * p));
}

template<bool Undo>
inline Vec update(Vec x, Vec y) {
	if constexpr (Undo) return subtract(x, y);
	else return low(_mm256_add_epi32(x, y));
}

template<bool Undo, int Bits>
inline void stage(Vec *x, int len) {
	constexpr int width = 1 << Bits;
	for (int i = 0; i < len; ++i) {
		Vec a[width];
#pragma GCC unroll 8
		for (int j = 0; j < width; ++j) a[j] = x[i + len * j];
#pragma GCC unroll 3
		for (int k = 1; k < width; k *= 2)
#pragma GCC unroll 8
			for (int j = 1; j < width; ++j)
				if (j & k) a[j] = update<Undo>(a[j], a[j - k]);
#pragma GCC unroll 8
		for (int j = 1; j < width; ++j) x[i + len * j] = a[j];
	}
}

inline void leaf(Vec *x, Vec *y) {
	constexpr int Bits = 3;
	stage<false, Bits>(x, 1);
	stage<false, Bits>(y, 1);
	for (int i = 0; i < (1 << Bits); ++i) x[i] = local(x[i], y[i]);
	stage<true, Bits>(x, 1);
}

inline void cover(Vec *x, Vec *y, int n) {
	if (n == 8) return leaf(x, y);
	if (n == 16) {
		stage<false, 1>(x, 8);
		stage<false, 1>(y, 8);
		leaf(x, y);
		leaf(x + 8, y + 8);
		return stage<true, 1>(x, 8);
	}
	if (n == 32) {
		stage<false, 2>(x, 8);
		stage<false, 2>(y, 8);
		for (int k = 0; k < n; k += 8) leaf(x + k, y + k);
		return stage<true, 2>(x, 8);
	}
	const int len = n / 8;
	stage<false, 3>(x, len);
	stage<false, 3>(y, len);
	for (int i = 0; i < n; i += len) cover(x + i, y + i, len);
	stage<true, 3>(x, len);
}

inline constexpr auto reciprocal = [] {
	std::array<Word, 21> a{0, 1};
	for (int i = 2; i <= 20; ++i) a[i] = p - Wide(p / i) * a[p % i] % p;
	return a;
}();
template <bool Inverse>
inline void weights(Word *out, int d, int skip) {
	out[0] = radix;
	int len = 1;
	for (int j = 0; j < d; ++j) if (j != skip) {
		const int diff = skip > j ? skip - j : j - skip;
		Word w = Inverse ? Wide(diff) * reciprocal[skip + 1] % p : Wide(skip + 1) * reciprocal[diff] % p;
		if (skip < j) w = p - w;
		if (len < 8) {
			for (int k = 0; k < len; ++k) out[k + len] = Wide(out[k]) * w % p;
		} else {
			const Word factor = Wide(w) * radix % p;
			for (int k = 0; k < len; k += 8) {
				const Vec a = _mm256_load_si256(reinterpret_cast<const Vec *>(out + k));
				_mm256_store_si256(reinterpret_cast<Vec *>(out + k + len), scale(a, factor));
			}
		}
		len *= 2;
	}
}
template <class T>
class Source {
	static constexpr bool native = std::is_same_v<T, mint_detail::Mint>;
	using Value = std::conditional_t<native, T, Word>;
	std::vector<Value> padded;
	const Value *data;
public:
	Source(const std::vector<T> &v, int n) {
		if constexpr (native) {
			if (int(v.size()) == n) {
				data = v.data();
				return;
			}
			padded = v;
			padded.resize(n, T(0));
		} else {
			padded.resize(n);
			for (int i = 0; i < int(v.size()); ++i) padded[i] = v[i].val();
		}
		data = padded.data();
	}

	Vec operator()(int i) const {
		Vec x;
		std::memcpy(&x, data + 8 * i, sizeof(x));
		return x;
	}
};

template <class T>
std::vector<T> convolution(const std::vector<T> &a, const std::vector<T> &b, int n) {
	const int count = n / 8, d = std::countr_zero(unsigned(count));
	constexpr bool native = std::is_same_v<T, mint_detail::Mint>;
	auto storage = fps_detail::allocate_fps_words(2 * n + count / 2);
	auto *result = reinterpret_cast<Vec *>(storage.get());
	auto *x = result + count, *y = x + count / 2;
	const Source<T> f(a, n), g(b, n);
	for (int i = 0; i < count; ++i) {
		result[i] = low(f(i));
		x[i] = low(g(i));
	}
	cover(result, x, count);
	auto *w = storage.get() + 2 * n;
	for (int bit = 0; bit < d; ++bit) {
		const int step = 1 << bit;
		weights<false>(w, d, bit);
		for (int k = 0; k < count / 2; ++k) {
			const int at = k + step + (k & -step);
			x[k] = scale(f(at), w[k]);
			y[k] = scale(g(at), w[k]);
		}
		cover(x, y, count / 2);
		weights<true>(w, d, bit);
		for (int k = 0; k < count / 2; ++k) {
			const int at = k + step + (k & -step);
			result[at] = subtract(result[at], scale(x[k], w[k]));
		}
	}
	std::vector<T> answer(n, T(0));
	if constexpr (native) {
		static_assert(sizeof(T) == sizeof(Word) && std::is_trivially_copyable_v<T>);
		std::memcpy(static_cast<void *>(answer.data()), result, n * sizeof(Word));
	} else for (int i = 0; i < count; ++i) {
		alignas(32) Word values[8];
		_mm256_store_si256(reinterpret_cast<Vec*>(values), scale(result[i], r2));
		for (int j = 0; j < 8; ++j) answer[8 * i + j] = T::raw(values[j]);
	}
	return answer;
}
}
#pragma GCC pop_options
#endif
#endif
