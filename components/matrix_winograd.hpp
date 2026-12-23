#ifndef CP_COMPONENTS_MATRIX_WINOGRAD_HPP
#define CP_COMPONENTS_MATRIX_WINOGRAD_HPP

#include "../math/mint.hpp"
#include "field_arithmetic.hpp"
#include "fps_workspace.hpp"
#include <algorithm>
#include <bit>
#include "assert.hpp"
#include <cstddef>
#include <cstdint>
#include <cstring>
#include <span>
#include <type_traits>
#include <utility>
#include <vector>

namespace matrix_detail::winograd {
using std::size_t, std::min;

inline bool fits(int n, int k, int m) {
#if CP_GCC_LINUX64
	const int lo = min({n, k, m}), hi = std::max({n, k, m});
	return lo >= 128 && hi <= (1 << 29) && hi <= 4LL * lo && field_detail::avx2();
#else
	(void)n;
	(void)k;
	(void)m;
	return false;
#endif
}

#if CP_GCC_LINUX64
#pragma GCC push_options
_Pragma("GCC target(\"avx2\")")
#pragma GCC optimize("O3")
using X = __m256i;
constexpr int P = mint::mod(), H = P / 2, R = (1ULL << 32) % P;
constexpr std::uint64_t dot_bound = [] {
	std::uint64_t x = 0;
	for (int i = 0; i < 3; ++i) x = ((x + UINT32_MAX) >> 32) * R + UINT32_MAX + 32ULL * H * H;
	return x;
}();
static_assert(dot_bound < (std::uint64_t(2 * P) << 32) && 2LL * P < INT32_MAX);

inline X splat(int v) {
	return _mm256_set1_epi32(v);
}
inline X add(X a, X b) {
	return _mm256_add_epi32(a, b);
}
inline X sub(X a, X b) {
	return _mm256_sub_epi32(a, b);
}
inline X plus(X a, X b) {
	X s = add(a, b);
	return _mm256_min_epu32(s, sub(s, splat(2 * P)));
}
inline X minus(X a, X b) {
	X s = sub(a, b);
	return _mm256_min_epu32(s, add(s, splat(2 * P)));
}
inline X norm(X x) {
	X outside = _mm256_cmpgt_epi32(_mm256_abs_epi32(x), splat(H));
	return sub(x, _mm256_sign_epi32(splat(P), x) & outside);
}
inline X pair(X x) {
	return _mm256_mul_epi32(x, _mm256_srli_epi64(x, 32));
}
inline X fold(X x) {
	return _mm256_add_epi64(_mm256_mul_epi32(_mm256_srli_epi64(x, 32), splat(R)), x & _mm256_set1_epi64x(0xffffffffu));
}
inline X montgomery_difference(X x) {
	return _mm256_sub_epi64(x, _mm256_mul_epu32(_mm256_mul_epu32(x, splat(-998244351)), splat(P)));
}
inline X high_words(X a, X b) {
	return _mm256_castps_si256(_mm256_shuffle_ps(_mm256_castsi256_ps(a), _mm256_castsi256_ps(b), 0xdd));
}
inline X finish(X a, X b) {
	X x = high_words(montgomery_difference(a), montgomery_difference(b));
	x = add(x, _mm256_srai_epi32(high_words(a, b), 31) & splat(P));
	return _mm256_min_epu32(x, add(x, splat(2 * P)));
}
inline X negative_totals(const X *b, int k, int step) {
	X s{};
	for (int t = 0; t < k; t += 2) s = _mm256_add_epi64(s, pair(b[t / 2 * step]));
	return _mm256_sub_epi64(X{}, s);
}

[[gnu::always_inline]] inline void accumulate(X (&s)[4][2], const X *a, const X *b, int pairs) {
#pragma GCC unroll 1
	for (int h = 0; h < pairs; ++h) {
		const X *yc = b + 2 * h;
#pragma GCC unroll 4
		for (int u = 0; u < 4; ++u) {
			long long value;
			std::memcpy(&value, reinterpret_cast<const char *>(a + h) + u * 8, 8);
			X x = _mm256_set1_epi64x(value);
			for (int v = 0; v < 2; ++v) s[u][v] = _mm256_add_epi64(s[u][v], pair(add(x, yc[v])));
		}
	}
}

template <int K>
[[gnu::noinline]] void leaf(const X *a, const X *b, X *c, int n, int k, int m) {
	static_assert(K == 0 || K == 64);
	if constexpr (K) n = k = m = K;
	assert(n <= 96 && k <= 96 && m <= 96);
	constexpr int groups = K ? 2 : 3;
	X col[2 * groups * (K ? 8 : 12)];
	for (int j = 0; j < m / 8; ++j)
		for (int t = 0; t < k; t += 32) {
			col[2 * groups * j + t / 16] = negative_totals(b + j * k + t, min(32, k - t), 2);
			col[2 * groups * j + t / 16 + 1] = negative_totals(b + j * k + t + 1, min(32, k - t), 2);
		}
	for (int i = 0; i < n; i += 4, a += k / 2) {
		alignas(32) long long row[groups * 4];
		for (int t = 0; t < k; t += 32) _mm256_store_si256(reinterpret_cast<X *>(row + t / 8), negative_totals(a + t / 2, min(32, k - t), 1));
		for (int j = 0; j < m / 8; ++j, c += 4) {
			X s[4][2]{};
#pragma GCC unroll 2
			for (int t = 0; t < k; t += 32) {
#pragma GCC unroll 4
				for (int u = 0; u < 4; ++u) {
					X r = _mm256_set1_epi64x(row[u + t / 8]);
					for (int v = 0; v < 2; ++v) s[u][v] = _mm256_add_epi64(s[u][v], _mm256_add_epi64(r, col[2 * groups * j + t / 16 + v]));
				}
				const int pairs = min(16, (k - t) / 2);
				accumulate(s, a + t / 2, b + j * k + t, pairs);
				if (t + 32 < k) for (auto &v : s) for (auto &x : v) x = fold(x);
			}
#pragma GCC unroll 4
			for (int u = 0; u < 4; ++u) c[u] = finish(s[u][0], s[u][1]);
		}
	}
}

constexpr int high_bound = (H + 65535) >> 16;
constexpr int bounded_terms = UINT32_MAX / high_bound / high_bound;

inline X bounded_totals(const X *a, int k, int step, X &peak) {
	X acc{}, sum{};
#pragma GCC unroll 4
	for (int i = 0; i < k / 2; ++i) {
		X x = a[i * step];
		acc = _mm256_add_epi64(acc, pair(x));
		sum = add(sum, _mm256_madd_epi16(x, x & splat(-65536)));
	}
	peak = _mm256_max_epu32(peak, add(sum, _mm256_shuffle_epi32(sum, 0xb1)));
	return _mm256_sub_epi64(X{}, acc);
}

template <int K>
[[gnu::noinline]] void bounded_leaf(const X *a, const X *b, X *c, int n, int k, int m) {
	if constexpr (K) n = k = m = K;
	assert(n <= 96 && k <= bounded_terms && m <= 96);
	alignas(32) long long row[K ? 16 : 24][4];
	X col[K ? 8 : 12][2], peak{};
	constexpr int limit = 2 * P - (K ? K : bounded_terms) * (2 * high_bound + 1) - 1;
	static_assert(K <= bounded_terms && bounded_terms <= 96 && limit > 0);
	for (int z = 0; z < n / 4; ++z) _mm256_store_si256(reinterpret_cast<X *>(row[z]), bounded_totals(a + z * (k / 2), k, 1, peak));
	for (int z = 0; z < m / 4; ++z) {
		col[z / 2][z % 2] = bounded_totals(b + (z / 2) * k + z % 2, k, 2, peak);
		if (_mm256_movemask_epi8(_mm256_cmpeq_epi32(peak, _mm256_min_epu32(peak, splat(limit)))) != -1) [[unlikely]]
			return leaf<K>(a, b, c, n, k, m);
	}
	int j = 0;
	for (; j + 4 <= m / 8; j += 4) for (int i = 0; i < n; ++i) {
		X s[4][2];
		for (int u = 0; u < 4; ++u) for (int v = 0; v < 2; ++v)
			s[u][v] = _mm256_add_epi64(_mm256_set1_epi64x(row[i / 4][i % 4]), col[j + u][v]);
#pragma GCC unroll 2
		for (int h = 0; h < k / 2; ++h) {
			long long value;
			std::memcpy(&value, reinterpret_cast<const char *>(a + i / 4 * (k / 2) + h) + i % 4 * 8, 8);
			X x = _mm256_set1_epi64x(value);
#pragma GCC unroll 4
			for (int u = 0; u < 4; ++u) for (int v = 0; v < 2; ++v)
				s[u][v] = _mm256_add_epi64(s[u][v], pair(add(x, b[(j + u) * k + 2 * h + v])));
		}
		for (int u = 0; u < 4; ++u) c[i / 4 * (m / 2) + (j + u) * 4 + i % 4] = finish(s[u][0], s[u][1]);
	}
	for (; j < m / 8; ++j) {
		for (int i = 0; i < n / 4; ++i) {
			X s[4][2];
#pragma GCC unroll 4
			for (int u = 0; u < 4; ++u)
				for (int v = 0; v < 2; ++v) s[u][v] = _mm256_add_epi64(_mm256_set1_epi64x(row[i][u]), col[j][v]);
			accumulate(s, a + i * (k / 2), b + j * k, k / 2);
#pragma GCC unroll 4
			for (int u = 0; u < 4; ++u) c[i * (m / 2) + j * 4 + u] = finish(s[u][0], s[u][1]);
		}
	}
}

template <bool reuse = false>
inline void run(X *__restrict a, X *__restrict b, X *__restrict c, int n, int k, int m, int depth, X *__restrict work) {
	if constexpr (reuse) assert(work || (n == k && k == m));
	if (!depth) {
		if (k == 64 && m == 64 && n == 64) return bounded_leaf<64>(a, b, c, n, k, m);
		if (k > 32 && k <= bounded_terms) return bounded_leaf<0>(a, b, c, n, k, m);
		return leaf<0>(a, b, c, n, k, m);
	}
	n /= 2, m /= 2, k /= 2;
	size_t l = size_t(n) * k / 8, r = size_t(m) * k / 8, h = size_t(n) * m / 8;
	X *s = reuse ? a + 2 * l : work, *t = reuse ? b + r : s + l;
	X *p = reuse ? (h <= l ? a : (h <= r ? b : work)) : t + r;
	X *scratch = reuse ? (work ? work + (h > l && h > r ? h : 0) : c + h) : p + h;
	const auto prod = [&](X *x, X *y, X *z) { run(x, y, z, n, k, m, depth - 1, scratch); };
	for (size_t i = 0; i < l; ++i) s[i] = norm(sub(a[i], a[i + 2 * l]));
	for (size_t i = 0; i < r; ++i) t[i] = norm(sub(b[i + 3 * r], b[i + r]));
	prod(s, t, c + 2 * h);
	prod(a, b, c);
	for (size_t i = 0; i < l; ++i) s[i] = norm(add(reuse ? sub(a[i], s[i]) : a[i + 2 * l], a[i + 3 * l]));
	for (size_t i = 0; i < r; ++i) t[i] = norm(sub(reuse ? sub(b[i + 3 * r], t[i]) : b[i + r], b[i]));
	prod(s, t, c + 3 * h);
	for (size_t i = 0; i < l; ++i) s[i] = norm(sub(s[i], a[i]));
	for (size_t i = 0; i < r; ++i) t[i] = norm(sub(b[i + 3 * r], t[i]));
	if constexpr (reuse) if (!work) scratch = b;
	prod(s, t, p);
	for (size_t i = 0; i < h; ++i) {
		X x = plus(c[i], p[i]);
		c[i + h] = plus(x, c[i + 3 * h]);
		c[i + 2 * h] = plus(x, c[i + 2 * h]);
		c[i + 3 * h] = plus(c[i + 2 * h], c[i + 3 * h]);
	}
	for (size_t i = 0; i < l; ++i) s[i] = norm(sub(a[i + l], s[i]));
	for (size_t i = 0; i < r; ++i) t[i] = norm(sub(t[i], b[i + 2 * r]));
	prod(s, b + 3 * r, p);
	for (size_t i = 0; i < h; ++i) c[i + h] = plus(c[i + h], p[i]);
	prod(a + 3 * l, t, p);
	for (size_t i = 0; i < h; ++i) c[i + 2 * h] = minus(c[i + 2 * h], p[i]);
	prod(a + l, b + 2 * r, p);
	for (size_t i = 0; i < h; ++i) c[i] = plus(c[i], p[i]);
}

template <bool flip>
[[gnu::noinline]] inline void partial_product(X *a, X *b, X *c, int n, int depth) {
	if (!depth) return run(a, b, c, n, n, n, 0, nullptr);
	n /= 2;
	const size_t h = size_t(n) * n / 8;
	auto left = flip ? b : a, right = flip ? a : b;
	const size_t q = flip ? 2 * h : h, r = flip ? h : 2 * h;
	X *a0 = left, *a1 = left + q, *a2 = left + r, *a3 = left + 3 * h;
	X *b0 = right, *b1 = right + q, *b2 = right + r, *b3 = right + 3 * h;
	X *c0 = c, *c1 = c + q, *c2 = c + r, *c3 = c + 3 * h;
	auto product = [&](X *u, X *v, X *z, X *scratch) {
		run(flip ? v : u, flip ? u : v, z, n, n, n, depth - 1, scratch);
	};
	for (size_t i = 0; i < h; ++i) c3[i] = norm(sub(a0[i], a2[i]));
	for (size_t i = 0; i < h; ++i) c1[i] = norm(sub(b3[i], b1[i]));
	product(c3, c1, c2, c0);
	for (size_t i = 0; i < h; ++i) b1[i] = norm(sub(b1[i], b0[i]));
	product(a0, b0, c0, c1);
	for (size_t i = 0; i < h; ++i) c3[i] = norm(sub(a3[i], c3[i]));
	for (size_t i = 0; i < h; ++i) b1[i] = norm(sub(b3[i], b1[i]));
	product(c3, b1, c1, b0);
	product(a1, b2, b0, c3);
	for (size_t i = 0; i < h; ++i) {
		c1[i] = plus(c0[i], c1[i]);
		c2[i] = plus(c2[i], c1[i]);
		c0[i] = plus(c0[i], b0[i]);
	}
	for (size_t i = 0; i < h; ++i) c3[i] = norm(sub(a1[i], norm(sub(add(a2[i], a3[i]), a0[i]))));
	for (size_t i = 0; i < h; ++i) {
		b2[i] = norm(sub(b1[i], b2[i]));
		b1[i] = norm(sub(b3[i], b1[i]));
	}
	run<true>(flip ? b3 : c3, flip ? c3 : b3, b0, n, n, n, depth - 1, nullptr);
	for (size_t i = 0; i < h; ++i) c1[i] = plus(c1[i], b0[i]);
	for (size_t i = 0; i < h; ++i) b3[i] = norm(add(a2[i], a3[i]));
	product(b3, b1, c3, b0);
	for (size_t i = 0; i < h; ++i) {
		c1[i] = plus(c1[i], c3[i]);
		c3[i] = plus(c2[i], c3[i]);
	}
	product(a3, b2, b0, b1);
	for (size_t i = 0; i < h; ++i) c2[i] = minus(c2[i], b0[i]);
}

[[gnu::noinline]] inline void compact_product(X *a, X *b, X *z, int n, int depth) {
	n /= 2;
	--depth;
	const size_t h = size_t(n) * n / 8;
	X *a0 = a, *a1 = a + h, *a2 = a + 2 * h, *a3 = a + 3 * h;
	X *b0 = b, *b1 = b + h, *b2 = b + 2 * h, *b3 = b + 3 * h;
	X *c0 = z + h, *c1 = a2, *c2 = z, *c3 = b0;
	for (size_t i = 0; i < h; ++i) a2[i] = norm(sub(a0[i], a2[i]));
	for (size_t i = 0; i < h; ++i) b1[i] = norm(sub(b3[i], b1[i]));
	run(a2, b1, c2, n, n, n, depth, c0);
	for (size_t i = 0; i < h; ++i) b1[i] = norm(sub(sub(b3[i], b1[i]), b0[i]));
	partial_product<false>(a0, b0, c0, n, depth);
	for (size_t i = 0; i < h; ++i) {
		a2[i] = norm(add(sub(a0[i], a2[i]), a3[i]));
		a0[i] = norm(sub(a2[i], a0[i]));
	}
	partial_product<true>(a2, b1, c3, n, depth);
	for (size_t i = 0; i < h; ++i) a1[i] = norm(sub(a1[i], a0[i]));
	for (size_t i = 0; i < h; ++i) b1[i] = norm(sub(b3[i], b1[i]));
	partial_product<false>(a1, b3, c1, n, depth);
	for (size_t i = 0; i < h; ++i) a1[i] = norm(add(a1[i], a0[i]));
	partial_product<true>(a0, b1, b3, n, depth);
	for (size_t i = 0; i < h; ++i) {
		X u = plus(c0[i], b3[i]);
		c2[i] = plus(c2[i], u);
		c1[i] = plus(plus(c1[i], u), c3[i]);
		c3[i] = plus(c3[i], c2[i]);
	}
	for (size_t i = 0; i < h; ++i) b1[i] = norm(sub(b1[i], b2[i]));
	run(a3, b1, b3, n, n, n, depth, a0);
	for (size_t i = 0; i < h; ++i) c2[i] = minus(c2[i], b3[i]);
	run(a1, b2, b3, n, n, n, depth, a0);
	for (size_t i = 0; i < h; ++i) c0[i] = plus(c0[i], b3[i]);
}

template <bool left, bool transpose = false, class T>
void pack(X *v, int n, int m, int depth, int i0, int j0, const T *a, int rows, int cols) {
	if (depth) {
		for (int q = 0; q < 4; ++q)
			pack<left, transpose>(
				v + (transpose ? q / 2 + q % 2 * 2 : q) * (size_t(n) * m / 32), n / 2, m / 2, depth - 1,
				i0 + q / 2 * (n / 2), j0 + q % 2 * (m / 2), a, rows, cols);
		return;
	}
	auto get = [&](int i, int j) __attribute__((target("avx2"))) {
		X x{};
		if (i0 + i < rows && j0 + j + 8 <= cols) std::memcpy(&x, a + size_t(i0 + i) * cols + j0 + j, 32);
		else if (i0 + i < rows && j0 + j < cols) std::memcpy(&x, a + size_t(i0 + i) * cols + j0 + j, (cols - j0 - j) * 4);
		if constexpr (left && std::is_same_v<T, unsigned>) {
			field_detail::ModularField<mint>::product_vector(x, R, (std::uint64_t(R) << 32) / P);
		}
		if constexpr (std::is_same_v<T, mint>) x = _mm256_min_epu32(x, sub(x, splat(P)));
		return sub(x, _mm256_cmpgt_epi32(x, splat(H)) & splat(P));
	};
	if constexpr (transpose && left) {
		const auto pack_pairs = [](X a, X b, X c, X d, X *p, int cols) __attribute__((target("avx2"))) {
			X x0 = _mm256_unpacklo_epi64(a, b), x1 = _mm256_unpackhi_epi64(a, b);
			X y0 = _mm256_unpacklo_epi64(c, d), y1 = _mm256_unpackhi_epi64(c, d);
			p[0] = _mm256_shuffle_epi32(_mm256_permute2x128_si256(x0, y0, 0x20), 0xb1);
			if (cols > 2) p[2] = _mm256_shuffle_epi32(_mm256_permute2x128_si256(x1, y1, 0x20), 0xb1);
			if (cols > 4) p[4] = _mm256_shuffle_epi32(_mm256_permute2x128_si256(x0, y0, 0x31), 0xb1);
			if (cols > 6) p[6] = _mm256_shuffle_epi32(_mm256_permute2x128_si256(x1, y1, 0x31), 0xb1);
		};
		for (int i = 0; i < n; i += 8, v += m)
			for (int j = 0; j < m; j += 8) {
				pack_pairs(get(i, j), get(i + 1, j), get(i + 4, j), get(i + 5, j), v + j, m - j);
				pack_pairs(get(i + 2, j), get(i + 3, j), get(i + 6, j), get(i + 7, j), v + j + 1, m - j);
			}
	} else if constexpr (transpose) {
		for (int j = 0; j < m; j += 8)
			for (int i = 0; i < n; i += 2) {
				X x = get(i, j), y = get(i + 1, j);
				X lo = _mm256_unpacklo_epi32(x, y), hi = _mm256_unpackhi_epi32(x, y);
				v[j / 8 * n + i / 2] = _mm256_permute2x128_si256(lo, hi, 0x20);
				if (j + 4 < m) v[j / 8 * n + (n + i) / 2] = _mm256_permute2x128_si256(lo, hi, 0x31);
			}
	} else if constexpr (left) {
		for (int i = 0; i < n; i += 4)
			for (int j = 0; j < m; j += 8) {
				X a0 = get(i, j), a1 = get(i + 1, j), a2 = get(i + 2, j), a3 = get(i + 3, j);
				X x0 = _mm256_unpacklo_epi64(a0, a1), x1 = _mm256_unpackhi_epi64(a0, a1);
				X y0 = _mm256_unpacklo_epi64(a2, a3), y1 = _mm256_unpackhi_epi64(a2, a3);
				*v++ = _mm256_permute2x128_si256(x0, y0, 0x20);
				if (j + 2 < m) *v++ = _mm256_permute2x128_si256(x1, y1, 0x20);
				if (j + 4 < m) *v++ = _mm256_permute2x128_si256(x0, y0, 0x31);
				if (j + 6 < m) *v++ = _mm256_permute2x128_si256(x1, y1, 0x31);
			}
	} else {
		for (int j = 0; j < m; j += 8)
			for (int i = 0; i < n; i += 2) {
				X x = get(i, j), y = get(i + 1, j);
				*v++ = _mm256_unpacklo_epi32(y, x);
				*v++ = _mm256_unpackhi_epi32(y, x);
			}
	}
}

template <class T>
class Product {
	static_assert(std::is_same_v<T, mint> || std::is_same_v<T, unsigned>);
	static_assert(sizeof(T) == 4 && std::is_trivially_copyable_v<T>);
	int h, inner, w, depth, d, n, k, m;
	bool transpose;
	size_t l, r, c;
	fps_detail::FpsWords memory;
	X *x = nullptr, *y = nullptr, *z;
	static int pad(int a, int unit) { return (a + unit - 1) / unit * unit; }
	bool square() const { return n == k && k == m; }

	X *input(bool left) {
		if (!x) {
			x = reinterpret_cast<X *>(memory.get());
			y = x + l / 8;
			if (!left && square()) std::swap(x, y);
		}
		return left ? x : y;
	}

public:
	Product(int rows, int width, int cols) : h(rows), inner(width), w(cols) {
		assert(fits(h, inner, w));
		depth = int(std::bit_width(unsigned(std::max({h, inner, w}) - 1) / 96));
		d = 1 << depth;
		n = pad(h, 4 * d), k = pad(inner, 2 * d), m = pad(w, 8 * d);
		const int tn = pad(w, 4 * d);
		transpose = !square() && n % (8 * d) == 0 && tn < m;
		if (transpose) m = std::exchange(n, tn);
		if (square() && k == 96 * d) ++depth, d *= 2;
		l = size_t(n) * k, r = size_t(k) * m, c = size_t(n) * m;
		size_t tail = c / 2;
		if (!square()) {
			tail = c + (l + r + c) / 12 + (c > l && c > r ? c / 4 : 0);
			if constexpr (std::is_same_v<T, unsigned>) tail = std::max({tail, l, r});
		}
		memory = fps_detail::allocate_fps_words(l + r + tail);
		z = reinterpret_cast<X *>(memory.get() + l + r);
	}
	std::span<unsigned> buffer(bool first) requires std::is_same_v<T, unsigned> {
		const size_t used = size_t(inner) * (first ? h : w);
		const auto offset = square() ? l + r + c / 2 - used : l + r;
		return {memory.get() + offset, used};
	}
	void left(const T *a) {
		if (transpose) pack<true, true>(input(false), m, k, depth, 0, 0, a, h, inner);
		else pack<true>(input(true), n, k, depth, 0, 0, a, h, inner);
	}
	void right(const T *b) {
		if (transpose) pack<false, true>(input(true), k, n, depth, 0, 0, b, inner, w);
		else pack<false>(input(false), k, m, depth, 0, 0, b, inner, w);
	}
	template <class Emit>
	void multiply(Emit emit) {
		assert(x && y);
		if (square()) compact_product(x, y, z, n, depth);
		else run<true>(x, y, z, n, k, m, depth, z + c / 8);
		std::vector<const unsigned *> tiles(size_t(d) * d);
		const int nr = n / d, nc = m / d;
		auto map = [&](auto &&self, const X *src, int side, int i, int j) -> void {
			if (side == 1) {
				tiles[size_t(i) * d + j] = reinterpret_cast<const unsigned *>(src);
				return;
			}
			for (int q = 0; q < 4; ++q)
				self(self, src + size_t(q) * nr * nc * side * side / 32, side / 2, i + q / 2 * (side / 2), j + q % 2 * (side / 2));
		};
		if (square()) {
			map(map, z + c / 32, d / 2, 0, 0);
			map(map, x + c / 16, d / 2, 0, d / 2);
			map(map, z, d / 2, d / 2, 0);
			map(map, y, d / 2, d / 2, d / 2);
		} else map(map, z, d, 0, 0);
		unsigned *row = reinterpret_cast<unsigned *>(x);
		if (transpose) {
			for (int i = 0; i < h; i += 8) {
				for (int j = 0; j < d; ++j) {
					const auto *from = tiles[size_t(j) * d + i / nc] + i % nc * 4;
					for (int r = 0; r < nr; r += 4) {
						X a[4];
						for (int k = 0; k < 4; ++k) {
							std::memcpy(a + k, from + r * nc + k * 8, 32);
							if constexpr (std::is_same_v<T, unsigned>) a[k] = _mm256_min_epu32(a[k], sub(a[k], splat(P)));
						}
						X lo = _mm256_unpacklo_epi32(a[0], a[1]), hi = _mm256_unpackhi_epi32(a[0], a[1]);
						X x = _mm256_unpacklo_epi32(a[2], a[3]), y = _mm256_unpackhi_epi32(a[2], a[3]);
						X b[4] = {
							_mm256_unpacklo_epi64(lo, x), _mm256_unpackhi_epi64(lo, x),
							_mm256_unpacklo_epi64(hi, y), _mm256_unpackhi_epi64(hi, y)
						};
						for (int k = 0; k < 4; ++k) {
							unsigned *p = row + size_t(k) * n + j * nr + r;
							std::memcpy(p, b + k, 16);
							std::memcpy(p + 4 * size_t(n), reinterpret_cast<const char *>(b + k) + 16, 16);
						}
					}
				}
				for (int k = 0; k < 8 && k + i < h; ++k) emit(i + k, std::span<const unsigned>(row + size_t(k) * n, w));
			}
			return;
		}
		for (int i = 0; i < h; ++i) {
			for (int j = 0; j < d; ++j) {
				const auto *from = tiles[size_t(i / nr) * d + j];
				for (int q = 0; q < nc; q += 8) {
					X x;
					std::memcpy(&x, from + ((i % nr) / 4) * nc * 4 + q * 4 + (i % 4) * 8, 32);
					if constexpr (std::is_same_v<T, unsigned>) x = _mm256_min_epu32(x, sub(x, splat(P)));
					std::memcpy(row + j * nc + q, &x, 32);
				}
			}
			emit(i, std::span<const unsigned>(row, w));
		}
	}
};
#pragma GCC pop_options
#endif
}

#endif
