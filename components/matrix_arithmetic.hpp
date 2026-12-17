#ifndef MATRIX_ARITHMETIC_HPP
#define MATRIX_ARITHMETIC_HPP

#include "simd_capabilities.hpp"
#include "matrix_base_arithmetic.hpp"
#include "field_arithmetic.hpp"

#include <algorithm>
#include <cassert>
#include <cstddef>
#include <cstdint>
#include <limits>
#include <memory>
#include <optional>
#include <type_traits>
#include <utility>
#include <vector>
#if CP_X86
#include <immintrin.h>
#endif

namespace matrix_detail {
using std::optional, std::nullopt;
using field_detail::SmallModint, field_detail::small_modint, field_detail::avx2, field_detail::ModularField;

inline auto residues(const auto &a, size_t extra = 0) {
	vector<uint32_t> b(a.size() + extra);
	for (size_t i = 0; i < a.size(); ++i) b[i] = a[i].val();
	return b;
}

template <class T, class F>
auto field(vector<T> &a, F &&f) {
	static_assert(!integer<T>);
	if constexpr (small_modint<T>) {
		auto work = residues(a);
		auto result = f.template operator()<ModularField<T>>(work);
		for (size_t i = 0; i < a.size(); ++i) a[i] = T::raw(work[i]);
		return result;
	} else return f.template operator()<Field<T>>(a);
}

#if CP_GCC_X86
#pragma GCC push_options
#pragma GCC optimize("O3")
#endif

#if CP_GNU_X86
inline bool avx512_product() {
#if CP_LIBRARY_AVX512
	static const bool supported = __builtin_cpu_supports("avx512f") && __builtin_cpu_supports("avx512dq");
	return avx2() && supported;
#else
	return false;
#endif
}

template <uint32_t mod, bool vec = false>
constexpr auto product_limits() {
	constexpr int64_t radius = mod / 2;
	constexpr int64_t residue = (uint64_t(1) << 32) % mod;
	constexpr int64_t bound = (int64_t(1) << 31) * residue + 0xffffffffu;
	constexpr int step = int(std::min<int64_t>(32, (std::numeric_limits<int64_t>::max() - bound) / (radius * (vec ? mod - 1 : radius))));
	return std::pair{step, int(residue)};
}

#if CP_LIBRARY_AVX512
template <uint32_t mod>
[[gnu::target("avx512f,avx512dq")]] __m512i reduce_product_avx512(__m512i sum) {
	const auto p = _mm512_set1_epi64(mod);
	const auto q = _mm512_cvt_roundpd_epi64(
		_mm512_mul_pd(_mm512_cvtepi64_pd(sum), _mm512_set1_pd(1.0 / mod)),
		_MM_FROUND_TO_NEG_INF | _MM_FROUND_NO_EXC);
	auto r = _mm512_sub_epi64(sum, _mm512_mullo_epi64(q, p));
	r = _mm512_mask_add_epi64(r, _mm512_cmp_epi64_mask(r, _mm512_setzero_si512(), _MM_CMPINT_LT), r, p);
	return _mm512_mask_sub_epi64(r, _mm512_cmp_epi64_mask(r, p, _MM_CMPINT_NLT), r, p);
}
#endif

template <uint32_t mod>
int32_t center(uint32_t x) {
	return x <= (mod - 1) / 2 ? int32_t(x) : int32_t(x) - int32_t(mod);
}

template <uint32_t mod, int rows, class X, class T, class Load, class Store>
[[gnu::always_inline]] inline void packed_product(const T *a, const T *b, uint32_t *c, int n, int k, int m, Load load, Store store) {
	typedef int32_t D __attribute__((vector_size(sizeof(X))));
	typedef uint64_t Q __attribute__((vector_size(sizeof(X))));
	auto mul = [](X &z, const X &x, const X &y) __attribute__((always_inline)) {
#if CP_GCC_X86
		asm("vpmuldq {%2,%1,%0|%0,%1,%2}" : "=v"(z) : "v"(x), "vm"(y));
#else
		z = (x << 32 >> 32) * (y << 32 >> 32);
#endif
	};
	constexpr int w = sizeof(X) / 4;
	constexpr bool vec = std::is_unsigned_v<T>;
	const auto [step, residue] = product_limits<mod, vec>();
	const int ld = vec ? 0 : k, full = n - n % rows;
	for (int j = 0; j < m; j += w) {
		int len = min(w, m - j);
		for (int i = 0; i < full; i += rows) {
			X s[rows][2]{};
			for (int t = 0; t < k; t += step) {
				for (int h = t; h < min(k, t + step); ++h) {
					X x;
					if constexpr (!vec) {
						auto *p = b + size_t(j) * k + size_t(h) * len;
						if (len == w) __builtin_memcpy(&x, p, sizeof(x));
						else load(x, p, len);
					}
#pragma GCC unroll 16
					for (int r = 0; r < rows; ++r) {
						if constexpr (vec) __builtin_memcpy(&x, b + size_t(h) * k + size_t(i + r) * w, sizeof(X));
						int v = vec ? center<mod>(a[h]) : a[size_t(i + r) * ld + h];
						X y = X(D{} + v), lo, hi;
						mul(lo, x, y);
						mul(hi, X(Q(x) >> 32), y);
						s[r][0] += lo;
						s[r][1] += hi;
					}
				}
				for (auto &row : s) for (X &x : row) {
					X y;
					mul(y, X(Q(x) >> 32), X{} + residue);
					x = y + (x & UINT32_MAX);
				}
			}
			for (int r = 0; r < rows; ++r) store(s[r], c + size_t(i + r) * m + j, len);
		}
	}
	if constexpr (rows > 1) if (full < n)
		packed_product<mod, rows / 2, X>(a + size_t(full) * ld, b + (vec ? size_t(full) * w : 0),
			c + size_t(full) * m, n - full, k, m, load, store);
}

#if CP_LIBRARY_AVX512
template <uint32_t mod, int rows = 8, class T>
[[gnu::target("avx512f,avx512dq")]] void product_packed_avx512(const T *a, const T *b, uint32_t *c, int n, int k, int m) {
	using X = __m512i;
	packed_product<mod, rows, X>(a, b, c, n, k, m,
		[](X &x, auto p, int w) __attribute__((target("avx512f"))) { x = _mm512_maskz_loadu_epi32((1u << w) - 1, p); },
		[](X *s, auto p, int w) __attribute__((target("avx512f,avx512dq"))) {
			auto l = reduce_product_avx512<mod>(s[0]), h = reduce_product_avx512<mod>(s[1]);
			_mm512_mask_storeu_epi32(p, (1u << w) - 1, l | _mm512_slli_epi64(h, 32));
		});
}
#endif

template <uint32_t mod, int rows = 4>
[[gnu::target("avx2")]] void product_packed_avx2(const int32_t *a, const int32_t *b, uint32_t *c, int n, int k, int m) {
	using X = __m256i;
	packed_product<mod, rows, X>(a, b, c, n, k, m,
		[](X &x, auto p, int w) __attribute__((target("avx2"))) {
			x = _mm256_maskload_epi32(p, _mm256_cmpgt_epi32(_mm256_set1_epi32(w), _mm256_setr_epi32(0, 1, 2, 3, 4, 5, 6, 7)));
		},
		[](X *s, auto p, int w) __attribute__((target("avx2"))) {
			for (int i = 0; i < w; ++i) {
				int64_t x = s[i % 2][i / 2] % int64_t(mod);
				p[i] = uint32_t(x < 0 ? x + mod : x);
			}
		});
}
#endif

template <class T>
vector<T> multiply(const vector<T> &a, const vector<T> &b, int n, int inner, int m) {
	if constexpr (!small_modint<T>) return basic_multiply(a, b, n, inner, m);
	else {
		if (m == 1 || !inner || uint64_t(n) * m <= 128u / unsigned(inner)) return basic_multiply(a, b, n, inner, m);
		vector<T> c(size_t(n) * m, T(0));
#if CP_GNU_X86
		if (m >= 8 && avx2()) {
			const int block = avx512_product() ? 16 : 8;
			auto x = std::make_unique_for_overwrite<int32_t[]>(a.size());
			auto y = std::make_unique_for_overwrite<int32_t[]>(b.size());
			auto z = std::make_unique_for_overwrite<uint32_t[]>(c.size());
			constexpr bool mont = std::is_same_v<T, mint_detail::Mint>;
			for (size_t i = 0; i < a.size(); ++i) {
				if constexpr (mont) x[i] = center<T::mod()>(a[i].v % T::mod());
				else x[i] = center<T::mod()>(a[i].val());
			}
			auto *out = y.get();
			for (int j = 0; j < m; j += block) {
				int width = min(block, m - j);
				for (int i = 0; i < inner; ++i) for (int t = 0; t < width; ++t)
					*out++ = center<T::mod()>(b[size_t(i) * m + j + t].val());
			}
#if CP_LIBRARY_AVX512
			if (block == 16) product_packed_avx512<T::mod()>(x.get(), y.get(), z.get(), n, inner, m);
			else
#endif
			product_packed_avx2<T::mod()>(x.get(), y.get(), z.get(), n, inner, m);
			for (size_t i = 0; i < c.size(); ++i) {
				if constexpr (mont) c[i] = T::word(z[i]);
				else c[i] = T::raw(z[i]);
			}
			return c;
		}
#endif
		auto left = residues(a);
		vector<uint32_t> column(inner);
		for (int j = 0; j < m; ++j) {
			for (int t = 0; t < inner; ++t) column[t] = b[size_t(t) * m + j].val();
			for (int i = 0; i < n; ++i) c[size_t(i) * m + j] = T::raw(ModularField<T>::dot(left.data() + size_t(i) * inner, column.data(), inner));
		}
		return c;
	}
}

#if CP_GCC_X86
#pragma GCC pop_options
#endif
}

#endif
