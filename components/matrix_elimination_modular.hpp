#ifndef MATRIX_ELIMINATION_MODULAR_HPP
#define MATRIX_ELIMINATION_MODULAR_HPP

#include "simd_capabilities.hpp"
#include "matrix_arithmetic.hpp"
#include <array>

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

	static constexpr V negative_inverse = [] { V v = Ops::mod; for (int i = 0; i < 4; ++i) v *= 2 - Ops::mod * v; return V(0) - v; }();
	static constexpr int batch = int(std::min<uint64_t>(8, (std::numeric_limits<int64_t>::max() - (Ops::mod - 1)) / (uint64_t(Ops::mod - 1) * (Ops::mod - 1))));
#if CP_GNU_X86
	template <int width>
	[[gnu::always_inline]] static inline void panel(V *dst, const V *const *src, const V *coeff, int count, int first, int length) {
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
		for (int k = 0; k < count; ++k) enc[k] = (uint64_t(coeff[k]) << 32) % Ops::mod;
		int j = 0;
		if constexpr (Ops::mod % 2) for (; j + width <= length; j += width) {
			Q e{}, o{};
			for (int k = 0; k < count; ++k) {
				Q a, x, y, b = Q(D{} + enc[k]);
				__builtin_memcpy(&a, src[k] + first + j, sizeof(a));
				product(x, a, b);
				product(y, a >> 32, b);
				e += x;
				o += y;
			}
			auto mont = [&](auto &v) __attribute__((always_inline)) {
				Q t;
				product(t, v, Q(D{} + negative_inverse));
				product(t, t, Q(D{} + Ops::mod));
				v += t;
			};
			mont(e);
			mont(o);
			D r = D((e >> 32) | (o & 0xffffffff00000000ULL)), d;
			__builtin_memcpy(&d, dst + j, sizeof(d));
			if constexpr (Ops::mod <= (1u << 30)) r += d;
			reduce(r, 2 * Ops::mod);
			reduce(r, Ops::mod);
			if constexpr (Ops::mod > (1u << 30)) {
				r += d;
				reduce(r, Ops::mod);
			}
			__builtin_memcpy(dst + j, &r, sizeof(r));
		}
		if (j < length) scalar(dst + j, src, coeff, count, first + j, length - j);
	}
	[[gnu::target("avx2")]] static void update256(V *dst, const V *const *src, const V *coeff, int count, int first, int length) {
		panel<8>(dst, src, coeff, count, first, length);
	}
#if CP_LIBRARY_AVX512
	[[gnu::target("avx512f")]] static void update512(V *dst, const V *const *src, const V *coeff, int count, int first, int length) {
		panel<16>(dst, src, coeff, count, first, length);
	}
#endif
#endif
	static void update(V *dst, const V *const *src, const V *coeff, int count, int first, int length) {
		if (!count || !length || std::none_of(coeff, coeff + count, [](V x) { return x != 0; })) return;
		if (count == 1) return Ops::axpy(dst, src[0] + first, length, coeff[0]);
#if CP_GNU_X86
#if CP_LIBRARY_AVX512
		if (length >= 32 && avx512_product()) { update512(dst, src, coeff, count, first, length); return; }
#endif
		if (length >= 16 && avx2()) { update256(dst, src, coeff, count, first, length); return; }
#endif
		scalar(dst, src, coeff, count, first, length);
	}
	static void scalar(V *dst, const V *const *src, const V *coeff, int count, int first, int length) {
		for (int j = 0; j < length; ++j) {
			uint64_t sum = dst[j];
			for (int k = 0; k < count; ++k) sum += uint64_t(src[k][first + j]) * coeff[k];
			dst[j] = sum % Ops::mod;
		}
	}
	static Elimination<Ops> run(vector<V> &a, int h, int stride, int columns, bool reduced) {
		Elimination<Ops> result;
		result.pivots.reserve(min(h, columns));
		vector<std::array<V, batch>> factors(h);
		std::array<const V *, batch> source;
		int rank = 0;
		for (int first = 0; first < columns && rank < h; first += batch) {
			int end = min(columns, first + batch), start = rank;
			for (int col = first; col < end && rank < h; ++col) {
				int p = rank, done = rank - start;
				auto value = [&](int i) {
					uint64_t v = a[size_t(i) * stride + col];
					for (int k = 0; k < done; ++k) v += uint64_t(source[k][col]) * factors[i][k];
					return V(v % Ops::mod);
				};
				while (p < h && !value(p)) ++p;
				if (p == h) {
					for (int i = rank; i < h; ++i) a[size_t(i) * stride + col] = 0;
					continue;
				}
				V *row = a.data() + size_t(rank) * stride;
				if (p != rank) {
					std::swap_ranges(row, row + stride, a.data() + size_t(p) * stride);
					std::swap(factors[p], factors[rank]);
					result.determinant = Ops::neg(result.determinant);
				}
				update(row + col, source.data(), factors[rank].data(), done, col, stride - col);
				result.determinant = Ops::mul(result.determinant, row[col]);
				Ops::scale(row + col + 1, stride - col - 1, Ops::inv(row[col]));
				row[col] = 1;
				source[rank - start] = row;
				for (int i = rank + 1; i < h; ++i) {
					V *dst = a.data() + size_t(i) * stride;
					factors[i][done] = Ops::neg(value(i));
					dst[col] = 0;
				}
				result.pivots.push_back(col);
				++rank;
			}
			for (int i = rank; i < h; ++i) update(a.data() + size_t(i) * stride + end, source.data(), factors[i].data(), rank - start, end, stride - end);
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
				for (int k = start; k < end; ++k) factors[i][k - start] = Ops::neg(dst[result.pivots[k]]);
				update(dst + first, source.data(), factors[i].data(), end - start, first, stride - first);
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
