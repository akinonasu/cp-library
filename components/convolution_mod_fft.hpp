#ifndef CONVOLUTION_MOD_FFT_HPP
#define CONVOLUTION_MOD_FFT_HPP

#include "compiler_features.hpp"
#include <array>
#include <bit>

#if CP_GCC_LINUX64
#include <immintrin.h>
#pragma GCC push_options
_Pragma("GCC target(\"avx2,fma\")")
#pragma GCC optimize("O3", "no-fast-math", "fp-contract=off")
namespace convolution_mod_detail::mixed::fft {
using Vec = __m256d;
struct Complex {
	Vec r, i;
};
struct Root {
	double r, i;
};
[[gnu::always_inline]] inline Vec broadcast(double val) { return _mm256_set1_pd(val); }
[[gnu::always_inline]] inline Complex broadcast(Root a) { return {broadcast(a.r), broadcast(a.i)}; }
[[gnu::always_inline]] inline Complex operator+(Complex a, Complex b) { return {a.r + b.r, a.i + b.i}; }
[[gnu::always_inline]] inline Complex operator-(Complex a, Complex b) { return {a.r - b.r, a.i - b.i}; }
[[gnu::always_inline]] inline Complex multiply(Complex a, Complex b) {
	return {_mm256_fmsub_pd(a.r, b.r, a.i * b.i), _mm256_fmadd_pd(a.r, b.i, a.i * b.r)};
}
[[gnu::always_inline]] inline Complex mul_conj(Complex a, Complex b) {
	return {_mm256_fmadd_pd(a.r, b.r, a.i * b.i), _mm256_fmsub_pd(a.i, b.r, a.r * b.i)};
}
[[gnu::always_inline]] inline Root multiply(Root a, Root b) {
	return {__builtin_fma(a.r, b.r, -a.i * b.i), __builtin_fma(a.r, b.i, a.i * b.r)};
}
struct Buffer {
	unsigned *words;
	Buffer operator+(unsigned i) const { return {words + 2 * i}; }
	Vec load() const { return _mm256_castsi256_pd(_mm256_load_si256(reinterpret_cast<const __m256i *>(words))); }
	void store(Vec x) const { _mm256_store_si256(reinterpret_cast<__m256i *>(words), _mm256_castpd_si256(x)); }
};
[[gnu::always_inline]] inline Complex get(Buffer x) { return {x.load(), (x + 4).load()}; }
[[gnu::always_inline]] inline void put(Buffer x, Complex a) {
	x.store(a.r);
	(x + 4).store(a.i);
}
[[gnu::always_inline]] inline Vec get(const unsigned *x) {
	return _mm256_cvtepi32_pd(_mm_load_si128(reinterpret_cast<const __m128i *>(x)));
}
struct Factors {
	Complex a, b, c;
};
struct Roots {
	Root a, b, c;
};

constexpr double phase(unsigned v) {
	unsigned h = std::bit_floor(v);
	unsigned x = v + h;
	x = ((x & 0x5555u) << 1) | ((x >> 1) & 0x5555u);
	x = ((x & 0x3333u) << 2) | ((x >> 2) & 0x3333u);
	x = ((x & 0x0f0fu) << 4) | ((x >> 4) & 0x0f0fu);
	x = ((x & 255u) << 8) | (x >> 8);
	return x * 0x1p-16;
}

constexpr Root cis(double x) {
	const int q = int(x + 0.5);
	const long double a = (x - q) * 1.57079632679489661923132169163975144L, b = -a * a;
	long double c = 1, s = 1;
	for (int k = 20; k >= 2; k -= 2) {
		c = 1 + c * b / (k * (k - 1));
		s = 1 + s * b / (k * (k + 1));
	}
	s *= a;
	return q == 0	? Root{double(c), double(s)}
		   : q == 1 ? Root{double(-s), double(c)}
		   : q == 2 ? Root{double(-c), double(-s)}
					: Root{double(s), double(-c)};
}
constexpr Roots roots(double x) { return {cis(x), cis(2 * x), cis(3 * x)}; }
[[gnu::always_inline]] inline Factors broadcast(Roots x) { return {broadcast(x.a), broadcast(x.b), broadcast(x.c)}; }

template <int kind> constexpr auto angles() {
	std::array<Roots, kind == 2 ? 1024 : 512> t{};
	for (unsigned i = kind != 0; i < t.size(); ++i) {
		if constexpr (!kind) t[i] = roots(phase(i + 512) - 0.25 / 512);
		if constexpr (kind == 1) t[i] = roots(phase(i) / 512);
		if constexpr (kind == 2) t[i] = roots(phase(i));
	}
	return t;
}
inline constexpr auto big = angles<0>();
inline constexpr auto small = angles<1>();
inline constexpr auto direct = angles<2>();

struct Table {
	Factors packed[128];
	Table() {
		for (unsigned i = 0; i < 128; ++i) {
			auto combine = [&](Root Roots::*p) __attribute__((target("avx2,fma"))) {
				const Roots *s = big.data() + i * 4;
				return Complex{_mm256_setr_pd((s[0].*p).r, (s[1].*p).r, (s[2].*p).r, (s[3].*p).r),
							   _mm256_setr_pd((s[0].*p).i, (s[1].*p).i, (s[2].*p).i, (s[3].*p).i)};
			};
			packed[i] = {combine(&Roots::a), combine(&Roots::b), combine(&Roots::c)};
		}
	}
	[[gnu::always_inline]] inline Factors at(unsigned j) const {
		if (j < 1024) return broadcast(direct[j]);
		const Roots &s = small[j >> 9], &b = big[j & 511];
		return broadcast({multiply(s.a, b.a), multiply(s.b, b.b), multiply(s.c, b.c)});
	}
	[[gnu::always_inline]] inline Factors group(unsigned j) const {
		const Roots &s = small[j >> 9];
		const Factors &b = packed[(j & 511) >> 2];
		return {multiply(b.a, broadcast(s.a)), multiply(b.b, broadcast(s.b)), multiply(b.c, broadcast(s.c))};
	}
};

struct Quad {
	Complex a, b, c, d;
};
[[gnu::always_inline]] inline Quad butterfly(Complex a, Complex b, Complex c, Complex d) {
	Complex u = a + c, v = a - c, w = b + d, z = b - d;
	return {u + w, u - w, {v.r - z.i, v.i + z.r}, {v.r + z.i, v.i - z.r}};
}
[[gnu::always_inline]] inline Quad forward(Quad q, Factors t) {
	return butterfly(q.a, multiply(q.b, t.a), multiply(q.c, t.b), multiply(q.d, t.c));
}
[[gnu::always_inline]] inline Quad inverse(Quad q, Factors t) {
	Complex u = q.a + q.b, v = q.a - q.b, w = q.c + q.d, z = q.c - q.d;
	return {u + w, mul_conj({v.r + z.i, v.i - z.r}, t.a), mul_conj(u - w, t.b), mul_conj({v.r - z.i, v.i + z.r}, t.c)};
}
[[gnu::always_inline]] inline void transpose4(Vec &a, Vec &b, Vec &c, Vec &d) {
	Vec u = _mm256_unpacklo_pd(a, b), v = _mm256_unpackhi_pd(a, b), w = _mm256_unpacklo_pd(c, d),
		x = _mm256_unpackhi_pd(c, d);
	a = _mm256_permute2f128_pd(u, w, 0x20);
	b = _mm256_permute2f128_pd(v, x, 0x20);
	c = _mm256_permute2f128_pd(u, w, 0x31);
	d = _mm256_permute2f128_pd(v, x, 0x31);
}
[[gnu::always_inline]] inline Quad transpose(Quad q) {
	transpose4(q.a.r, q.b.r, q.c.r, q.d.r);
	transpose4(q.a.i, q.b.i, q.c.i, q.d.i);
	return q;
}
[[gnu::always_inline]] inline Quad get4(Buffer x, unsigned step) {
	return {get(x), get(x + step), get(x + 2 * step), get(x + 3 * step)};
}
[[gnu::always_inline]] inline void put4(Buffer x, unsigned step, Quad q) {
	put(x, q.a);
	put(x + step, q.b);
	put(x + 2 * step, q.c);
	put(x + 3 * step, q.d);
}
[[gnu::always_inline]] inline void forward_stage(Buffer x, unsigned len, Factors t) {
	for (unsigned k = 0; k < len / 2; k += 8) put4(x + k, len / 2, forward(get4(x + k, len / 2), t));
}
[[gnu::always_inline]] inline void inverse_stage(Buffer x, unsigned len, Factors t) {
	for (unsigned k = 0; k < len / 2; k += 8) put4(x + k, len / 2, inverse(get4(x + k, len / 2), t));
}
[[gnu::always_inline]] inline Quad mult(Quad a, Quad b) {
	return {multiply(a.a, b.a), multiply(a.b, b.b), multiply(a.c, b.c), multiply(a.d, b.d)};
}
[[gnu::always_inline]] inline void leaf(Buffer x, Buffer y, unsigned j, const Table &p) {
	Factors a = p.at(j), b = p.group(4 * j);
	Quad q = forward(transpose(forward(get4(x, 8), a)), b);
	Quad r = forward(transpose(forward(get4(y, 8), a)), b);
	put4(x, 8, inverse(transpose(inverse(mult(q, r), b)), a));
}

template <unsigned n> inline void solve(Buffer x, Buffer y, unsigned j, const Table &p) {
	Factors a = p.at(j);
	forward_stage(x, n, a);
	forward_stage(y, n, a);
	for (unsigned i = 0; i < 4; ++i) {
		const unsigned offset = i * (n / 2);
		if constexpr (n == 64) leaf(x + offset, y + offset, 4 * j + i, p);
		else solve<n / 4>(x + offset, y + offset, 4 * j + i, p);
	}
	inverse_stage(x, n, a);
}

inline void top8(const unsigned *a, Buffer x, unsigned n, Factors u, Vec k) {
	unsigned s = n / 8;
	for (unsigned j = 0; j < s; j += 4) {
		auto part = [&](unsigned k0) __attribute__((target("avx2,fma"))) {
			Vec c = get(a + j + k0 + n / 2) * k;
			return Complex{get(a + j + k0) + c, c};
		};
		put4(x + 2 * j, 2 * s, forward({part(0), part(s), part(2 * s), part(3 * s)}, u));
	}
}

inline void last2(Buffer x, Buffer out, unsigned n) {
	Vec s = broadcast(1. / n), t = broadcast(0.7071067811865475244 / n);
	for (unsigned j = 0; j < n / 2; j += 4) {
		Complex a = get(x + j * 2), b = get(x + n + j * 2), u = a + b, v = a - b;
		(out + j).store(u.r * s);
		(out + n + j).store(u.i * s);
		(out + n / 2 + j).store((v.r + v.i) * t);
		(out + n + n / 2 + j).store((v.i - v.r) * t);
	}
}

inline void approximate(const unsigned *a, const unsigned *b, Buffer out, Buffer work, unsigned n) {
	static const Table p;
	for (unsigned i = 0; i < 2; ++i) {
		Buffer x = work + n * i, y = out + 64;
		Factors r = p.at(2 + i);
		Vec k = broadcast(i ? -0.7071067811865475244 : 0.7071067811865475244);
		top8(a, x, n, r, k);
		top8(b, y, n, r, k);
		for (unsigned t = 0; t < 4; ++t) {
			const unsigned offset = t * (n / 4), j = 8 + 4 * i + t;
			if (n == (1u << 19)) solve<65536>(x + offset, y + offset, j, p);
			else if (n == (1u << 17)) solve<16384>(x + offset, y + offset, j, p);
			else solve<4096>(x + offset, y + offset, j, p);
		}
		inverse_stage(x, n / 2, r);
	}
	last2(work, out, n);
}
}
#pragma GCC pop_options
#endif
#endif
