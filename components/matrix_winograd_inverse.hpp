#ifndef CP_COMPONENTS_MATRIX_WINOGRAD_INVERSE_HPP
#define CP_COMPONENTS_MATRIX_WINOGRAD_INVERSE_HPP

#include "../math/matrix.hpp"
#include "matrix_winograd.hpp"
#include "mint_inner_product.hpp"
#include <algorithm>
#include <bit>
#include <cstdint>
#include <cstring>
#include <optional>
#include <vector>

#if CP_GCC_LINUX64
#pragma GCC push_options
_Pragma("GCC target(\"avx2\")")
#pragma GCC optimize("O3")
namespace matrix_detail::winograd {
struct Inverse {
	int n, depth, side, stride, tile;

	explicit Inverse(int n) : n(n), depth(std::bit_width(unsigned((n - 1) / 64))),
		side(((n - 1) / (8 << depth) + 1) * 8), stride(side / 8), tile(side * stride) {}
	int padded() const { return side << depth; }

	static X centered(X v) {
		v = _mm256_min_epu32(v, sub(v, splat(P)));
		return sub(v, _mm256_cmpgt_epi32(v, splat(H)) & splat(P));
	}
	void left(X* __restrict__ x, const X* __restrict__ a, int len) const {
		for (int i = 0; i < len; i += stride * 4) for (int j = i; j < i + stride; ++j) {
			X u = centered(a[j]), v = centered(a[j + stride]);
			X p = centered(a[j + 2 * stride]), q = centered(a[j + 3 * stride]);
			X x0 = _mm256_unpacklo_epi64(u, v), x1 = _mm256_unpackhi_epi64(u, v);
			X y0 = _mm256_unpacklo_epi64(p, q), y1 = _mm256_unpackhi_epi64(p, q);
			*x++ = _mm256_permute2x128_si256(x0, y0, 0x20);
			*x++ = _mm256_permute2x128_si256(x1, y1, 0x20);
			*x++ = _mm256_permute2x128_si256(x0, y0, 0x31);
			*x++ = _mm256_permute2x128_si256(x1, y1, 0x31);
		}
	}
	void right(X* __restrict__ y, const X* __restrict__ b, int len) const {
		for (int t = 0; t < len; t += tile) for (int j = t; j < t + stride; ++j) {
			for (int i = j; i < j + tile; i += 2 * stride) {
				X u = centered(b[i]), v = centered(b[i + stride]);
				*y++ = _mm256_unpacklo_epi32(v, u);
				*y++ = _mm256_unpackhi_epi32(v, u);
			}
		}
	}
	template<int op>
	void unpack(X* __restrict__ q, const X* __restrict__ z, int len) const {
		for (int t = 0; t < len; t += stride * 4) for (int i = t; i < t + stride; ++i) {
			for (int u = 0; u < 4; ++u) {
				int p = i + stride * u;
				X x = *z++;
				if constexpr (op < 0) x = minus(X{}, x);
				if constexpr (op > 0) x = plus(q[p], x);
				q[p] = x;
			}
		}
	}
	void lift(const X* b, const mint* v, mint* r, int size) const {
		if (size > side) {
			int h = size / 2, len = h * h / 8;
			lift(b, v, r, h);
			lift(b + len, v + h, r, h);
			lift(b + 2 * len, v, r + h, h);
			lift(b + 3 * len, v + h, r + h, h);
			return;
		}
		const auto* p = reinterpret_cast<const unsigned*>(b);
		for (int i = 0; i < side; ++i) for (int j = 0; j < side; ++j)
			r[i] += mint::word(p[i * side + j]) * v[j];
	}
	[[gnu::noinline]] bool diagonal(X* a, mint* witness) const {
		auto* p = reinterpret_cast<unsigned*>(a);
		int pivot[64];
		for (int i = 0; i < side; ++i) {
			int k = i;
			while (k < side && mint::word(p[k * side + i]) == mint(0)) ++k;
			if (k == side) {
				for (int t = 0; t < i; ++t) witness[t] = -mint::word(p[t * side + i]);
				witness[i] = 1;
				return false;
			}
			pivot[i] = k;
			X* row = a + i * stride;
			if (k != i) std::swap_ranges(row, row + stride, a + k * stride);
			unsigned inv = mint::word(p[i * side + i]).inv().val();
			unsigned ratio = (std::uint64_t(inv) << 32) / P;
			p[i * side + i] = R;
			for (int t = 0; t < stride; ++t) ModularField<mint>::product_vector(row[t], inv, ratio);
			for (int j = 0; j < side; ++j) if (j != i) {
				unsigned x = mint::word(p[j * side + i]).val();
				unsigned q = (std::uint64_t(x) << 32) / P;
				p[j * side + i] = 0;
				for (int t = 0; t < stride; ++t) {
					X y = row[t];
					ModularField<mint>::product_vector(y, x, q);
					a[j * stride + t] = minus(a[j * stride + t], y);
				}
			}
		}
		for (int i = side - 1; i >= 0; --i) if (i != pivot[i])
			for (int j = 0; j < side; ++j) std::swap(p[j * side + i], p[j * side + pivot[i]]);
		return true;
	}
	bool solve(X* a, X* scratch, mint* witness, int level) const {
		if (!level) return diagonal(a, witness);
		if (!solve(a, scratch, witness, level - 1)) return false;
		int h = side << (level - 1), len = h * h / 8;
		X *b = a + len, *c = b + len, *d = c + len;
		X *x = scratch, *y = x + len, *z = y + len;
		auto product = [&] { run(x, y, z, h, h, h, level - 1, z + len); };
		left(x, c, len); right(y, a, len); product(); unpack<-1>(c, z, len);
		left(x, c, len); right(y, b, len); product(); unpack<1>(d, z, len);
		if (!solve(d, scratch, witness + h, level - 1)) {
			std::vector<mint> v(h);
			lift(b, witness + h, v.data(), h);
			lift(a, v.data(), witness, h);
			for (int i = 0; i < h; ++i) witness[i] = -witness[i];
			return false;
		}
		left(x, a, len); product(); unpack<-1>(b, z, len);
		left(x, b, len); right(y, d, len); product(); unpack<0>(b, z, len);
		left(x, b, len); right(y, c, len); product(); unpack<1>(a, z, len);
		left(x, d, len); product(); unpack<0>(c, z, len);
		return true;
	}
	template<class Emit>
	void blocks(X* p, int i, int j, int s, const Emit& visit) const {
		if (s == side) return visit(reinterpret_cast<unsigned*>(p), i, j);
		for (int q = 0; q < 4; ++q)
			blocks(p + q * (s * s / 32), i + q / 2 * (s / 2), j + q % 2 * (s / 2), s / 2, visit);
	}
	std::optional<Matrix<mint>> apply(const Matrix<mint>& a) const {
		int size = padded();
		auto memory = fps_detail::allocate_fps_words(2 * size * size);
		X* data = reinterpret_cast<X*>(memory.get());
		blocks(data, 0, 0, size, [&](unsigned* p, int i, int j) {
			for (int t = 0; t < side; ++t, p += side) {
				int len = i + t < n ? std::clamp(n - j, 0, side) : 0;
				if (len) std::memcpy(p, a.data() + (i + t) * n + j, len * 4);
				if (len < side) std::fill(p + len, p + side, 0);
				if (i == j && i + t >= n) p[t] = R;
			}
		});
		std::vector<mint> witness(size);
		if (!solve(data, data + size * size / 8, witness.data(), depth)) {
			memory.reset();
			for (int i = 0; i < n; ++i)
				if (mint_detail::inner_product(a.data() + i * n, witness.data(), n) != mint(0)) return a.inverse();
			return std::nullopt;
		}
		Matrix<mint> res(n);
		blocks(data, 0, 0, size, [&](const unsigned* p, int i, int j) {
			int len = std::min(n - j, side);
			if (len > 0) for (int t = 0; t < side && i + t < n; ++t, p += side)
				std::memcpy(static_cast<void*>(res.data() + (i + t) * n + j), p, len * 4);
		});
		return res;
	}
};
}
#pragma GCC pop_options
#endif

#endif
