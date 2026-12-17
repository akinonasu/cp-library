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
		auto at = [&](size_t i) { return b.data() + i * n; };
		bool any = false;
		for (int i = k + 1; i < n; ++i) {
			V factor = factors[i] = Ops::mul(at(i)[k - 1], inverse);
			if (!factor) continue;
			any = true;
			Ops::axpy(at(i) + k, at(k) + k, n - k, Ops::neg(factor));
			at(i)[k - 1] = 0;
		}
		if (!any) return;
		for (int j = 0; j < n; ++j) at(j)[k] = Ops::add(at(j)[k], Ops::dot(at(j) + k + 1, factors.data() + k + 1, n - k - 1));
	}

	using Rows = const V *const *;
	static constexpr V mod = Ops::mod;
	static constexpr V neg_inv = [] { V v = mod; for (int i = 0; i < 4; ++i) v *= 2 - mod * v; return -v; }();
	static constexpr int batch = mod <= (1u << 30) ? 16 : 4;
#if CP_GNU_X86
	template <class Q> [[gnu::always_inline]] static void product(Q &r, const Q &a, const Q &b) {
#if CP_GCC_X86
		asm("vpmuludq {%2,%1,%0|%0,%1,%2}" : "=v"(r) : "v"(a), "vm"(b));
#else
		r = (a & UINT32_MAX) * (b & UINT32_MAX);
#endif
	}
	template <class D> [[gnu::always_inline]] static void reduce(D &r, V m) {
#if CP_GCC_X86
		asm("vpminud {%2,%1,%0|%0,%1,%2}" : "=v"(r) : "v"(r), "vm"(r - m));
#else
		r = r < r - m ? r : r - m;
#endif
	}
	template <int width>
	[[gnu::always_inline]] static inline void panel(V *dst, Rows src, const V *coeff, int count, int first, int length) {
		typedef V D __attribute__((vector_size(width * 4)));
		typedef uint64_t Q __attribute__((vector_size(width * 4)));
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
			auto split = [&](Q &v) __attribute__((always_inline)) {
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
	[[gnu::noinline]] static void update(V *dst, Rows src, const V *coeff, int count, int first, int length) {
		if (!length || std::none_of(coeff, coeff + count, [](V x) { return x != 0; })) return;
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
#if defined(__AVX512F__)
	static constexpr int lanes = 16;
#else
	static constexpr int lanes = 8;
#endif
	typedef V U __attribute__((vector_size(lanes * 4), aligned(1), may_alias));
	typedef uint64_t X __attribute__((vector_size(lanes * 4)));
	[[gnu::target("avx2")]] static X pair(X x) {
		asm("vpmuldq {%2,%1,%0|%0,%1,%2}" : "=v"(x) : "v"(x), "v"(x >> 32));
		return x;
	}
	[[gnu::target("avx2")]] static X mont(X x) {
		X t;
		product(t, x, X{} + neg_inv);
		product(t, t, X{} + mod);
		return x + t;
	}
	[[gnu::target("avx2")]] static U centered(const V *a) {
		U x = *reinterpret_cast<const U *>(a);
		return x - ((x > mod / 2) & mod);
	}
	[[gnu::target("avx2")]] static int update_rows(V *a, int n, int stride, Rows src, V **f, int first) {
		constexpr int tile = 512;
		const int start = first;
		first -= (first - stride) & (lanes - 1);
		const int len = stride - first;
		n -= n % 4;
		for (int k = 0; k < batch; ++k) Ops::scale(f[k], n, (1ULL << 32) % mod);
		for (int l = 0; l < len; l += tile) {
			X b[tile / lanes][batch + 2];
			int cols = min(tile, len - l) / lanes;
			for (int j = 0; j < cols; ++j) {
				X *y = b[j];
				y[batch] = y[batch + 1] = X{};
				int at = first + l + lanes * j;
				U mask;
				for (int i = 0; i < lanes; ++i) mask[i] = -V(at + i >= start);
				for (int k = 0; k < batch; k += 2) {
					U x = centered(src[k] + at) & mask, z = centered(src[k + 1] + at) & mask;
					asm("vpunpckldq {%2,%1,%0|%0,%1,%2}" : "=v"(y[k]) : "v"(z), "v"(x));
					asm("vpunpckhdq {%2,%1,%0|%0,%1,%2}" : "=v"(y[k + 1]) : "v"(z), "v"(x));
					for (int v = 0; v < 2; ++v) y[batch + v] += pair(y[k + v]);
				}
			}
			for (int i = 0; i < n; i += 4) {
				int r[4][batch];
				V any = 0;
				int64_t sum[4]{};
				for (int u = 0; u < 4; ++u) {
					for (int k = 0; k < batch; ++k) any |= (r[u][k] = center<mod>(f[k][i + u]));
					for (int k = 0; k < batch; k += 2) sum[u] += int64_t(r[u][k]) * r[u][k + 1];
				}
				if (!any) continue;
				for (int j = 0; j < cols; ++j) {
					X *y = b[j], s[4][2];
					for (int u = 0; u < 4; ++u)
						for (int v = 0; v < 2; ++v) s[u][v] = X{} - uint64_t(sum[u]) - y[batch + v];
#pragma GCC unroll 2
					for (int k = 0; k < batch; k += 2)
						for (int u = 0; u < 4; ++u) {
							uint64_t w;
							__builtin_memcpy(&w, r[u] + k, 8);
							for (int v = 0; v < 2; ++v) s[u][v] += pair(X(U(X{} + w) + U(y[k + v])));
						}
					for (int u = 0; u < 4; ++u) {
						U *to = reinterpret_cast<U *>(a + size_t(i + u) * stride + first + l + j * lanes);
						alignas(lanes * 4) U x;
						asm("vshufps {$221,%2,%1,%0|%0,%1,%2,221}" : "=v"(x) : "v"(mont(s[u][0])), "v"(mont(s[u][1])));
						x += *to + mod;
						reduce(x, 2 * mod);
						reduce(x, mod);
						*to = x;
					}
				}
			}
		}
		return n;
	}
#endif
	static void update_many(V *a, int n, int stride, Rows src, V **f, int first, int count) {
		int next = 0;
		V c[batch];
#if CP_GCC_LINUX64
		if constexpr (mod < (1u << 30) && mod % 2)
			if (first >= (stride & (lanes - 1)) && count == batch && stride - first >= 24 && n >= 16 && avx2())
				next = update_rows(a, n, stride, src, f, first);
#endif
		for (int i = next; i < n; ++i) {
			for (int k = 0; k < count; ++k) c[k] = f[k][i];
			update(a + size_t(i) * stride + first, src, c, count, first, stride - first);
		}
	}
	template <bool det_only = false>
	static Elimination<Ops> run(vector<V> &a, int h, int stride, int columns, bool reduced) {
		auto at = [&](size_t i) { return a.data() + i * stride; };
		Elimination<Ops> result;
		result.pivots.reserve(min(h, columns));
		vector<V> factors(size_t(h) * batch);
		V *f[batch], c[batch];
		const V *src[batch];
		int rank = 0;
		for (int first = 0; first < columns && rank < h; first += batch) {
			int end = min(columns, first + batch), start = rank;
			V active = 0;
			for (int col = first; col < end && rank < h; ++col) {
				int p = rank, done = rank - start;
				V *v = f[done] = factors.data() + size_t(done) * h;
				for (int i = rank; i < h; ++i) v[i] = det_only ? at(i)[col] : std::exchange(at(i)[col], V{});
				if (active) {
					for (int k = 0; k < done; ++k) c[k] = src[k][col];
					update(v + rank, f, c, done, rank, h - rank);
				}
				while (p < h && !v[p]) ++p;
				if (p == h) {
					if constexpr (det_only) return {{}, 0};
					continue;
				}
				V *row = at(rank);
				if (p != rank) {
					std::swap_ranges(row + col + 1, row + stride, at(p) + col + 1);
					result.determinant = Ops::neg(result.determinant);
				}
				V pivot = std::exchange(v[p], v[rank]);
				if (active) {
					for (int k = 0; k < done; ++k) c[k] = std::exchange(f[k][p], f[k][rank]);
					update(row + col + 1, src, c, done, col + 1, stride - col - 1);
				}
				result.determinant = Ops::mul(result.determinant, pivot);
				Ops::scale(row + col + 1, stride - col - 1, Ops::inv(pivot));
				row[col] = 1;
				src[done] = row;
				for (int i = rank + 1; i < h; ++i) active |= (v[i] = Ops::neg(v[i]));
				result.pivots.push_back(col);
				++rank;
			}
			if (!active) continue;
			int count = rank - start;
			for (int k = 0; k < count; ++k) f[k] += rank;
			update_many(at(rank), h - rank, stride, src, f, end, count);
		}
		bool full = rank == columns;
		if (reduced) for (int end = rank; end > 0;) {
			int start = std::max(0, end - batch);
			for (int k = end - 1; k >= start; --k) {
				int col = result.pivots[k], first = full ? columns : col + 1;
				const V *row = at(k);
				for (int i = start; i < k; ++i) {
					V *dst = at(i);
					if (V x = dst[col]) Ops::axpy(dst + first, row + first, stride - first, Ops::neg(x));
					dst[col] = 0;
				}
			}
			int first = full ? columns : result.pivots[start] + 1;
			for (int k = start; k < end; ++k) src[k - start] = at(k);
			for (int i = 0; i < start; ++i) {
				V *dst = at(i);
				for (int k = start; k < end; ++k) c[k - start] = Ops::neg(dst[result.pivots[k]]);
				update(dst + first, src, c, end - start, first, stride - first);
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
