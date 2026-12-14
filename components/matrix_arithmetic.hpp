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

template <class T>
auto residues(const vector<T> &a) {
	vector<uint32_t> b(a.size());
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

template <uint32_t mod>
void product_scalar(const uint32_t *a, const uint32_t *b, uint32_t *c, int n, int inner, int m) {
	constexpr int step = mod <= (uint32_t(1) << 30) ? 16 : 4;
	for (int i = 0; i < n; ++i) for (int j = 0; j < m; j += 32) {
		int width = min(32, m - j);
		for (int k = 0; k < inner; k += step) {
			uint64_t sums[32]{};
			for (int t = k; t < min(inner, k + step); ++t) {
				uint64_t x = a[size_t(i) * inner + t];
				const auto *row = b + size_t(t) * m + j;
				for (int s = 0; s < width; ++s) sums[s] += x * row[s];
			}
			for (int s = 0; s < width; ++s) c[size_t(i) * m + j + s] = (sums[s] + c[size_t(i) * m + j + s]) % mod;
		}
	}
}

#if CP_GNU_X86
inline bool avx512_product() {
#if CP_LIBRARY_AVX512
	static const bool supported = __builtin_cpu_supports("avx512f") && __builtin_cpu_supports("avx512dq");
	return avx2() && supported;
#else
	return false;
#endif
}

template <uint32_t mod>
constexpr auto product_limits() {
	constexpr int64_t radius = mod / 2;
	constexpr int64_t residue = (uint64_t(1) << 32) % mod;
	constexpr int64_t folded_bound = (int64_t(1) << 31) * residue + 0xffffffffu;
	constexpr int step = int(std::min<int64_t>(32, (std::numeric_limits<int64_t>::max() - folded_bound) / (radius * radius)));
	return std::pair{step, int(residue)};
}

#if CP_LIBRARY_AVX512
template <uint32_t mod>
__attribute__((target("avx512f,avx512dq"))) __m512i reduce_product_avx512(__m512i sum) {
	const auto p = _mm512_set1_epi64(mod);
	const auto q = _mm512_cvt_roundpd_epi64(
		_mm512_mul_pd(_mm512_cvtepi64_pd(sum), _mm512_set1_pd(1.0 / mod)),
		_MM_FROUND_TO_NEG_INF | _MM_FROUND_NO_EXC);
	auto r = _mm512_sub_epi64(sum, _mm512_mullo_epi64(q, p));
	r = _mm512_mask_add_epi64(r, _mm512_cmp_epi64_mask(r, _mm512_setzero_si512(), _MM_CMPINT_LT), r, p);
	return _mm512_mask_sub_epi64(r, _mm512_cmp_epi64_mask(r, p, _MM_CMPINT_NLT), r, p);
}

template <uint32_t mod, int rows = 8>
__attribute__((target("avx512f,avx512dq"))) void product_packed_avx512(const int32_t *a, const int32_t *b, uint32_t *c, int n, int inner, int m) {
	const auto [step, residue] = product_limits<mod>();
	int i = 0;
	for (int j = 0; j < m; j += 16) {
		for (i = 0; i + rows <= n; i += rows) {
			const int width = min(16, m - j);
			const __mmask16 active = (1u << width) - 1;
			__m512i sums[rows][2]{};
			for (int k = 0; k < inner; k += step) {
				for (int t = k; t < min(inner, k + step); ++t) {
					auto x = _mm512_maskz_loadu_epi32(active, b + size_t(j) * inner + size_t(t) * width);
					auto y = _mm512_srli_epi64(x, 32);
					for (int r = 0; r < rows; ++r) {
						auto z = _mm512_set1_epi32(a[size_t(i + r) * inner + t]);
						sums[r][0] = _mm512_add_epi64(sums[r][0], _mm512_mul_epi32(x, z));
						sums[r][1] = _mm512_add_epi64(sums[r][1], _mm512_mul_epi32(y, z));
					}
				}
				for (int r = 0; r < rows; ++r) for (int q = 0; q < 2; ++q) {
					auto x = sums[r][q];
					sums[r][q] = _mm512_add_epi64(_mm512_mul_epi32(_mm512_srli_epi64(x, 32), _mm512_set1_epi32(residue)), _mm512_and_si512(x, _mm512_set1_epi64(0xffffffffu)));
				}
			}
			for (int r = 0; r < rows; ++r) {
				auto even = reduce_product_avx512<mod>(sums[r][0]), odd = reduce_product_avx512<mod>(sums[r][1]);
				_mm512_mask_storeu_epi32(c + size_t(i + r) * m + j, active, _mm512_or_si512(even, _mm512_slli_epi64(odd, 32)));
			}
		}
	}
	if constexpr (rows > 1) {
		if (i < n) product_packed_avx512<mod, rows / 2>(a + size_t(i) * inner, b, c + size_t(i) * m, n - i, inner, m);
	}
}
#endif

template <uint32_t mod, int rows = 4>
__attribute__((target("avx2"))) void product_packed_avx2(const int32_t *a, const int32_t *b, uint32_t *c, int n, int inner, int m) {
	const auto [step, residue] = product_limits<mod>();
	auto reduce = [](int64_t sum) {
		int64_t r = sum % int64_t(mod);
		return uint32_t(r < 0 ? r + mod : r);
	};
	int i = 0;
	for (; i + rows <= n; i += rows) {
		for (int j = 0; j < m; j += 8) {
			int width = min(8, m - j);
			auto active = _mm256_cmpgt_epi32(_mm256_set1_epi32(width), _mm256_setr_epi32(0, 1, 2, 3, 4, 5, 6, 7));
			__m256i sums[rows][2]{};
			for (int k = 0; k < inner; k += step) {
				for (int t = k; t < min(inner, k + step); ++t) {
					auto x = _mm256_maskload_epi32(b + size_t(j) * inner + size_t(t) * width, active);
					auto y = _mm256_srli_epi64(x, 32);
					for (int r = 0; r < rows; ++r) {
						auto z = _mm256_set1_epi32(a[size_t(i + r) * inner + t]);
						sums[r][0] = _mm256_add_epi64(sums[r][0], _mm256_mul_epi32(x, z));
						sums[r][1] = _mm256_add_epi64(sums[r][1], _mm256_mul_epi32(y, z));
					}
				}
				for (int r = 0; r < rows; ++r) for (int q = 0; q < 2; ++q) {
					auto x = sums[r][q];
					sums[r][q] = _mm256_add_epi64(_mm256_mul_epi32(_mm256_srli_epi64(x, 32), _mm256_set1_epi32(residue)), _mm256_and_si256(x, _mm256_set1_epi64x(0xffffffffu)));
				}
			}
			for (int r = 0; r < rows; ++r) {
				int64_t even[4], odd[4];
				_mm256_storeu_si256(reinterpret_cast<__m256i *>(even), sums[r][0]);
				_mm256_storeu_si256(reinterpret_cast<__m256i *>(odd), sums[r][1]);
				uint32_t result[8];
				for (int q = 0; q < 4; ++q) result[q * 2] = reduce(even[q]), result[q * 2 + 1] = reduce(odd[q]);
				_mm256_maskstore_epi32(reinterpret_cast<int *>(c + size_t(i + r) * m + j), active, _mm256_loadu_si256(reinterpret_cast<const __m256i *>(result)));
			}
		}

	}
	if constexpr (rows == 4) {
		if (i < n) product_packed_avx2<mod, 1>(a + size_t(i) * inner, b, c + size_t(i) * m, n - i, inner, m);
	}
}

template <uint32_t mod>
int32_t center(uint32_t x) {
	return x <= (mod - 1) / 2 ? int32_t(x) : int32_t(x) - int32_t(mod);
}

template <uint32_t mod, class T>
void pack_columns(int32_t *out, const vector<T> &a, int n, int m, int block) {
	for (int j = 0; j < m; j += block) {
		int width = min(block, m - j);
		for (int i = 0; i < n; ++i) for (int q = 0; q < width; ++q) {
			const auto &x = a[size_t(i) * m + j + q];
			if constexpr (std::is_same_v<T, uint32_t>) *out++ = center<mod>(x);
			else *out++ = center<mod>(x.val());
		}
	}
}

#endif

template <class T>
vector<T> multiply(const vector<T> &a, const vector<T> &b, int n, int inner, int m) {
	if constexpr (!small_modint<T>) return basic_multiply(a, b, n, inner, m);
	else {
		if (m == 1 || !inner || uint64_t(n) * m <= 128u / unsigned(inner)) return basic_multiply(a, b, n, inner, m);
		vector<T> c(size_t(n) * m, T(0));
#if CP_GNU_X86
		if (inner >= 8 && m >= 8 && avx2()) {
			const int block = avx512_product() ? 16 : 8;
			auto x = std::make_unique_for_overwrite<int32_t[]>(a.size());
			auto y = std::make_unique_for_overwrite<int32_t[]>(b.size());
			auto z = std::make_unique_for_overwrite<uint32_t[]>(c.size());
			constexpr bool mont = std::is_same_v<T, mint_detail::Mint>;
			for (size_t i = 0; i < a.size(); ++i) {
				if constexpr (mont) x[i] = center<T::mod()>(a[i].v % T::mod());
				else x[i] = center<T::mod()>(a[i].val());
			}
			pack_columns<T::mod()>(y.get(), b, inner, m, block);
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
		auto x = residues(a), y = residues(b);
		vector<uint32_t> z(c.size());
		product_scalar<T::mod()>(x.data(), y.data(), z.data(), n, inner, m);
		for (size_t i = 0; i < c.size(); ++i) c[i] = T::raw(z[i]);
		return c;
	}
}

#if CP_GCC_X86
#pragma GCC pop_options
#endif
}

#endif
