#ifndef MATRIX_ELIMINATION_MODULAR_HPP
#define MATRIX_ELIMINATION_MODULAR_HPP

#include "simd_capabilities.hpp"
#include "matrix_arithmetic.hpp"

namespace matrix_detail {
#if CP_GCC_X86
#pragma GCC push_options
#pragma GCC optimize("O3")
#endif
template <class Ops>
struct ModularElimination {
	using V = typename Ops::V;
	static void hessenberg(vector<V> &b, int n, int k, V inverse, vector<V> &factors) {
		bool any = false;
		for (int i = k + 1; i < n; ++i) {
			V factor = factors[i] = Ops::mul(b[size_t(i) * n + k - 1], inverse);
			if (!factor) continue;
			any = true;
			Ops::axpy(b.data() + size_t(i) * n + k, b.data() + size_t(k) * n + k, n - k, Ops::neg(factor));
			b[size_t(i) * n + k - 1] = 0;
		}
		if (!any) return;
		for (int j = 0; j < n; ++j) {
			auto *row = b.data() + size_t(j) * n;
			row[k] = Ops::add(row[k], Ops::dot(row + k + 1, factors.data() + k + 1, n - k - 1));
		}
	}

	using Rows = const V *const *;
	static constexpr V mod = Ops::mod;
	static constexpr V neg_inv = [] { V v = mod; for (int i = 0; i < 4; ++i) v *= 2 - mod * v; return -v; }();
	static constexpr int batch = mod <= (1u << 30) ? 16 : 4;
#if CP_GNU_X86
	template <int width>
	[[gnu::always_inline]] static inline void panel(V *dst, Rows src, const V *coeff, int count, int first, int length) {
		typedef uint32_t D __attribute__((vector_size(width * 4)));
		typedef uint64_t Q __attribute__((vector_size(width * 4)));
#if CP_GCC_X86
		auto product = [](auto &r, const auto &a, const auto &b) __attribute__((always_inline)) {
			asm("vpmuludq {%2,%1,%0|%0,%1,%2}" : "=v"(r) : "v"(a), "vm"(b));
		};
		auto reduce = [](auto &r, V m) __attribute__((always_inline)) {
			asm("vpminud {%2,%1,%0|%0,%1,%2}" : "=v"(r) : "v"(r), "vm"(r - m));
		};
#else
		auto product = [](auto &r, const auto &a, const auto &b) __attribute__((always_inline)) {
			r = (a & UINT32_MAX) * (b & UINT32_MAX);
		};
		auto reduce = [](auto &r, V m) __attribute__((always_inline)) { r = r < r - m ? r : r - m; };
#endif
		V enc[batch];
		for (int k = 0; k < count; ++k) enc[k] = (uint64_t(coeff[k]) << 32) % mod;
		int j = 0;
		if constexpr (mod % 2) for (; j + width <= length; j += width) {
			Q e{}, o{};
			for (int k = 0; k < count; ++k) {
				Q a, x, y, b = Q(D{} + enc[k]);
				__builtin_memcpy(&a, src[k] + first + j, sizeof(a));
				product(x, a, b);
				product(y, a >> 32, b);
				e += x;
				o += y;
			}
			D r = D((e >> 32) | (o & 0xffffffff00000000ULL)), d;
			auto split = [&](auto &v) __attribute__((always_inline)) {
				Q t;
				product(t, v, Q(D{} - neg_inv));
				product(v, t, Q(D{} + mod));
			};
			split(e);
			split(o);
			D v = D{} + mod - D((e >> 32) | (o & 0xffffffff00000000ULL));
			__builtin_memcpy(&d, dst + j, sizeof(d));
			if constexpr (mod <= (1u << 30)) {
				reduce(r, 2 * mod);
				r += d + v;
				reduce(r, 2 * mod);
			} else {
				reduce(r, mod);
				r += v;
				reduce(r, mod);
				r += d;
			}
			reduce(r, mod);
			__builtin_memcpy(dst + j, &r, sizeof(r));
		}
		if (j < length) (width == 16 && j + 8 <= length ? update256 : scalar)(dst + j, src, coeff, count, first + j, length - j);
	}
	[[gnu::target("avx2")]] static void update256(V *dst, Rows src, const V *coeff, int count, int first, int length) {
		panel<8>(dst, src, coeff, count, first, length);
	}
#if CP_LIBRARY_AVX512
	[[gnu::target("avx512f")]] static void update512(V *dst, Rows src, const V *coeff, int count, int first, int length) {
		panel<16>(dst, src, coeff, count, first, length);
	}
#endif
#endif
	static void update(V *dst, Rows src, const V *coeff, int count, int first, int length) {
		if (!count || !length || std::none_of(coeff, coeff + count, [](V x) { return x != 0; })) return;
		if (count == 1) return Ops::axpy(dst, src[0] + first, length, coeff[0]);
#if CP_GNU_X86
#if CP_LIBRARY_AVX512
		if (length >= 32 && avx512_product()) return update512(dst, src, coeff, count, first, length);
#endif
		if (length >= 16 && avx2()) return update256(dst, src, coeff, count, first, length);
#endif
		scalar(dst, src, coeff, count, first, length);
	}
	static void scalar(V *dst, Rows src, const V *coeff, int count, int first, int length) {
		for (int j = 0; j < length; ++j) {
			uint64_t sum = dst[j];
			for (int k = 0; k < count; ++k) sum += uint64_t(src[k][first + j]) * coeff[k];
			dst[j] = sum % mod;
		}
	}
#if CP_GCC_LINUX64
	using X = __m256i;
	typedef unsigned U __attribute__((vector_size(32)));
	[[gnu::target("avx2")]] static X pair(X x) { return _mm256_mul_epi32(x, _mm256_srli_epi64(x, 32)); }
	[[gnu::target("avx2")]] static __m256 mont(X x) {
		return __m256(x + _mm256_mul_epu32(_mm256_mul_epu32(x, _mm256_set1_epi32(neg_inv)), _mm256_set1_epi32(mod)));
	}
	[[gnu::target("avx2")]] static X centered(const V *a) {
		U x = U(_mm256_loadu_si256((const X *)a));
		return X(x - ((x > mod / 2) & mod));
	}
	[[gnu::target("avx2")]] static int update_rows(V *a, int n, int stride, Rows src, Rows f, int first) {
		constexpr int tile = 512;
		const V start = first;
		first -= (first - stride) & 7;
		const int len = stride - first;
		n -= n % 4;
		for (int l = 0; l < len; l += tile) {
			X b[tile / 8][batch + 2];
			int cols = min(tile, len - l) / 8;
			for (int j = 0; j < cols; ++j) {
				X *y = b[j];
				y[batch] = y[batch + 1] = X{};
				int at = first + l + 8 * j;
				X mask = X(U{0, 1, 2, 3, 4, 5, 6, 7} + V(at) >= start);
				for (int k = 0; k < batch; k += 2) {
					X x = centered(src[k] + at) & mask, z = centered(src[k + 1] + at) & mask;
					y[k] = _mm256_unpacklo_epi32(z, x);
					y[k + 1] = _mm256_unpackhi_epi32(z, x);
					for (int v = 0; v < 2; ++v) y[batch + v] += pair(y[k + v]);
				}
			}
			for (int i = 0; i < n; i += 4) {
				int r[4][batch];
				V any = 0;
				int64_t sum[4]{};
				for (int u = 0; u < 4; ++u) {
					for (int k = 0; k < batch; ++k) {
						int x = (uint64_t(f[k][i + u]) << 32) % mod;
						any |= x;
						r[u][k] = x > int(mod / 2) ? x - int(mod) : x;
					}
					for (int k = 0; k < batch; k += 2) sum[u] += int64_t(r[u][k]) * r[u][k + 1];
				}
				if (!any) continue;
				for (int j = 0; j < cols; ++j) {
					X *y = b[j], s[4][2];
					for (int u = 0; u < 4; ++u)
						for (int v = 0; v < 2; ++v) s[u][v] = _mm256_set1_epi64x(-sum[u]) - y[batch + v];
#pragma GCC unroll 2
					for (int k = 0; k < batch; k += 2)
						for (int u = 0; u < 4; ++u) {
							long long w;
							__builtin_memcpy(&w, r[u] + k, 8);
							for (int v = 0; v < 2; ++v) s[u][v] += pair(_mm256_add_epi32(_mm256_set1_epi64x(w), y[k + v]));
						}
					for (int u = 0; u < 4; ++u) {
						auto *to = (X *)(a + size_t(i + u) * stride + first + l + j * 8);
						U x = U(_mm256_shuffle_ps(mont(s[u][0]), mont(s[u][1]), 0xdd));
						x += U(_mm256_loadu_si256(to)) + mod;
						x = U(_mm256_min_epu32(X(x), X(x - 2 * mod)));
						_mm256_storeu_si256(to, _mm256_min_epu32(X(x), X(x - mod)));
					}
				}
			}
		}
		return n;
	}
#endif
	static Elimination<Ops> run(vector<V> &a, int h, int stride, int columns, bool reduced) {
		Elimination<Ops> result;
		result.pivots.reserve(min(h, columns));
		vector<V> factors(size_t(h) * batch);
		V *f[batch], c[batch];
		const V *source[batch];
		int rank = 0;
		for (int first = 0; first < columns && rank < h; first += batch) {
			int end = min(columns, first + batch), start = rank;
			V active = 0;
			for (int col = first; col < end && rank < h; ++col) {
				int p = rank, done = rank - start;
				V *v = f[done] = factors.data() + size_t(done) * h;
				for (int i = rank; i < h; ++i) v[i] = std::exchange(a[size_t(i) * stride + col], V{});
				if (active) {
					for (int k = 0; k < done; ++k) c[k] = source[k][col];
					update(v + rank, f, c, done, rank, h - rank);
				}
				while (p < h && !v[p]) ++p;
				if (p == h) continue;
				V *row = a.data() + size_t(rank) * stride;
				if (p != rank) {
					std::swap_ranges(row + col + 1, row + stride, a.data() + size_t(p) * stride + col + 1);
					result.determinant = Ops::neg(result.determinant);
				}
				V pivot = std::exchange(v[p], v[rank]);
				if (active) {
					for (int k = 0; k < done; ++k) c[k] = std::exchange(f[k][p], f[k][rank]);
					update(row + col + 1, source, c, done, col + 1, stride - col - 1);
				}
				result.determinant = Ops::mul(result.determinant, pivot);
				Ops::scale(row + col + 1, stride - col - 1, Ops::inv(pivot));
				row[col] = 1;
				source[done] = row;
				for (int i = rank + 1; i < h; ++i) active |= (v[i] = Ops::neg(v[i]));
				result.pivots.push_back(col);
				++rank;
			}
			if (!active) continue;
			int next = 0, count = rank - start;
			for (int k = 0; k < count; ++k) f[k] += rank;
#if CP_GCC_LINUX64
			if constexpr (mod < (1u << 30) && mod % 2)
				if (count == batch && stride - end >= 24 && h - rank >= 16 && avx2())
					next = update_rows(a.data() + size_t(rank) * stride, h - rank, stride, source, f, end);
#endif
			for (int i = next; i < h - rank; ++i) {
				for (int k = 0; k < count; ++k) c[k] = f[k][i];
				update(a.data() + size_t(rank + i) * stride + end, source, c, count, end, stride - end);
			}
		}
		bool full = rank == columns;
		if (reduced) for (int end = rank; end > 0;) {
			int start = std::max(0, end - batch);
			for (int k = end - 1; k >= start; --k) {
				int col = result.pivots[k], first = full ? columns : col + 1;
				const V *row = a.data() + size_t(k) * stride;
				for (int i = start; i < k; ++i) {
					V *dst = a.data() + size_t(i) * stride;
					if (V x = dst[col]) Ops::axpy(dst + first, row + first, stride - first, Ops::neg(x));
					dst[col] = 0;
				}
			}
			int first = full ? columns : result.pivots[start] + 1;
			for (int k = start; k < end; ++k) source[k - start] = a.data() + size_t(k) * stride;
			for (int i = 0; i < start; ++i) {
				V *dst = a.data() + size_t(i) * stride;
				for (int k = start; k < end; ++k) c[k - start] = Ops::neg(dst[result.pivots[k]]);
				update(dst + first, source, c, end - start, first, stride - first);
				for (int k = start; k < end; ++k) dst[result.pivots[k]] = 0;
			}
			end = start;
		}
		return result;
	}
};
#if CP_GCC_X86
#pragma GCC pop_options
#endif
}

#endif
