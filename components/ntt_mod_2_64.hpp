#ifndef CP_NTT_MOD_2_64_HPP
#define CP_NTT_MOD_2_64_HPP

#include "compiler_features.hpp"
#if CP_GCC_LINUX64
#include <array>
#include <bit>
#include <cstddef>
#include <cstdint>
#include <immintrin.h>

#pragma GCC push_options
#pragma GCC optimize("O3")
_Pragma("GCC target(\"avx2\")")
namespace ntt_u64_detail {
using W = std::uint32_t;
using U = std::uint64_t;
using V = __m256i;
using std::size_t;
constexpr W power(W x, W k, W p) {
	W y = 1;
	while (k) {
		if (k & 1) y = U(y) * x % p;
		x = U(x) * x % p;
		k >>= 1;
	}
	return y;
}
struct Prime {
	W p, root, scale;
	constexpr W times(W a, W b) const { return U(a) * b % p; }
	constexpr W bar(W x) const { return (U(x) << 32) / p; }
};
inline constexpr auto primes = [] {
	std::array<Prime, 5> a{{{536608769, 3, 0}, {536215553, 3, 0}, {533463041, 3, 0}, {532283393, 3, 0}, {531628033, 5, 0}}};
	for (auto &m : a) {
		const auto r = W((U(1) << 32) % m.p);
		m.scale = m.times(r, m.times(r, r));
		for (auto t : a)
			if (t.p != m.p) m.scale = m.times(m.scale, power(t.p, m.p - 2, m.p));
	}
	return a;
}();
inline V imm(W x) { return _mm256_set1_epi32(x); }
inline V add(V a, V b) { return _mm256_add_epi32(a, b); }
inline V sub(V a, V b) { return _mm256_sub_epi32(a, b); }
inline V addq(V a, V b) { return _mm256_add_epi64(a, b); }
inline V mul(V a, V b) { return _mm256_mul_epu32(a, b); }
inline V prod(V a, V b) { return _mm256_mullo_epi32(a, b); }
inline V high(V x) { return _mm256_srli_epi64(x, 32); }
inline V blend(V even, V odd) { return _mm256_blend_epi32(high(even), odd, 0xaa); }
inline V limit(V a, V m) { return _mm256_min_epu32(a, sub(a, m)); }
inline V load(const void *a) { return _mm256_load_si256(static_cast<const V *>(a)); }
inline void store(void *a, V v) { _mm256_store_si256(static_cast<V *>(a), v); }
struct alignas(32) Factor {
	V w, q;
	Factor(W x, W y) : w(imm(x)), q(imm(y)) {}
	Factor(const Prime &m, W x) : Factor(x, m.bar(x)) {}
};
enum class Mode { Both, Keep, Reuse, Square };
struct Kernel {
	Prime mod;
	W *root, *inv, *cube, *icube;
	static constexpr size_t table_size(size_t n) { return 5 * n / 16; }
	Kernel(Prime m, W *table, size_t n) : mod(m), root(table), inv(root + n / 8), cube(inv + n / 8), icube(cube + n / 32) {
		build(root, n / 16, mod.root);
		build(cube, n / 64, mod.times(mod.root, mod.times(mod.root, mod.root)));
		invert(inv, n / 16, root);
		invert(icube, n / 64, cube);
	}
	alignas(32) V px = imm(mod.p), px2 = imm(2 * mod.p), px4 = imm(4 * mod.p);
	static size_t index(size_t k) { return k + (k & ~size_t(7)); }
	static Factor get(const W *a, size_t k) { return Factor(a[index(k)], a[index(k) + 8]); }
	V p() const { return px; }
	V p2() const { return px2; }
	V p4() const { return px4; }
	V diff(V x, V y) const { return sub(add(x, p2()), y); }
	V times(V x, const Factor &r) const {
		auto q = blend(mul(x, r.q), mul(high(x), r.q));
		V t = sub(prod(x, r.w), prod(q, p()));
		asm("" : "+x"(t));
		return t;
	}
	V signed_times(V x, const Factor &r) const {
		V q = blend(_mm256_mul_epi32(x, r.q), _mm256_mul_epi32(high(x), r.q));
		V t = sub(prod(x, r.w), prod(q, p()));
		asm("" : "+x"(t));
		return t;
	}
	V signed_squeeze(V x) const { return sub(x, prod(_mm256_srai_epi32(x, 29), p())); }
	V read_times(const V *a, const Factor &r) const {
		const auto x = *a;
		const auto next = _mm256_loadu_si256(reinterpret_cast<const V *>(reinterpret_cast<const char *>(a) + sizeof(W)));
		auto q = blend(mul(x, r.q), mul(next, r.q));
		V t = sub(prod(x, r.w), prod(q, p()));
		asm("" : "+x"(t));
		return t;
	}
	[[gnu::noinline]] void invert(W *__restrict__ r, size_t count, const W *forward_roots) const {
		for (size_t k = 0; k < 8; k++) {
			W v = k ? mod.p - forward_roots[3 * std::bit_floor(k) - 1 - k] : 1;
			r[k] = v <= mod.p / 2 ? v : v - mod.p;
			r[k + 8] = ((U(v) << 32) + mod.p / 2) / mod.p;
		}
		const auto rev = _mm256_setr_epi32(7, 6, 5, 4, 3, 2, 1, 0);
		const auto half = imm(mod.p / 2);
		for (size_t h = 8; h < count; h *= 2) {
			for (size_t j = 0; j < 2 * h; j += 16) {
				auto i = 4 * h - 16 - j;
				const auto z = _mm256_permutevar8x32_epi32(load(forward_roots + i), rev);
				const auto q = _mm256_permutevar8x32_epi32(load(forward_roots + i + 8), rev);
				const auto rmod = prod(q, p());
				auto y = sub(_mm256_and_si256(_mm256_cmpgt_epi32(z, half), p()), z);
				auto u = sub(_mm256_sub_epi32(_mm256_setzero_si256(), q), _mm256_cmpgt_epi32(rmod, half));
				store(r + 2 * h + j, y);
				store(r + 2 * h + j + 8, u);
			}
		}
	}
	[[gnu::noinline]] void build(W *__restrict__ r, size_t count, W primitive) const {
		r[0] = 1;
		r[8] = mod.bar(1) + 1;
		for (size_t h = 1; h < count; h *= 2) {
			const W e = (mod.p - 1) / (4 * h);
			const W w = power(primitive, e, mod.p);
			if (h < 8) {
				for (size_t j = 0; j < h; ++j) {
					const W z = mod.times(r[j], w);
					r[h + j] = z;
					r[h + j + 8] = mod.bar(z) + 1;
				}
			} else {
				const Factor by(mod, w), radix(mod, (U(1) << 32) % mod.p);
				for (size_t i = 0; i < 2 * h; i += 16) {
					const auto z = limit(times(load(r + i), by), p());
					const auto t = limit(times(z, radix), p());
					store(r + 2 * h + i, z);
					store(r + 2 * h + i + 8, add(prod(t, imm(mod.p - 2)), imm(1)));
				}
			}
		}
	}
	template <bool small = false>
	[[gnu::always_inline]] void forward(V (&a)[4], const Factor &x, const Factor &y, const Factor &z) const {
		const V u = add(small ? a[0] : limit(a[0], p4()), p2());
		const V v = add(small ? a[1] : limit(a[1], p4()), p());
		const V c = times(a[2], x), d = times(a[3], x);
		const V s = add(u, c), t = sub(u, c), r = times(add(v, d), y), q = times(sub(v, d), z);
		a[0] = add(s, r);
		a[1] = sub(s, r);
		a[2] = add(t, q);
		a[3] = sub(t, q);
	}
	[[gnu::noinline]] void unit(V *a, size_t h) const {
		const auto z = get(root, 1);
		for (size_t i = 0; i < h; ++i) {
			const V u = limit(a[i], p4()), v = limit(a[i + h], p4()), c = limit(a[i + 2 * h], p4()),
					d = limit(a[i + 3 * h], p4());
			const V s = limit(add(u, c), p4()), t = limit(sub(add(u, p4()), c), p4());
			const V r = limit(add(v, d), p4()), q = add(times(sub(add(v, p4()), d), z), p());
			a[i] = add(s, r);
			a[i + h] = sub(add(s, p4()), r);
			a[i + 2 * h] = add(t, q);
			a[i + 3 * h] = diff(t, q);
		}
	}
	[[gnu::always_inline]] void triple(V *__restrict__ a, size_t h, const Factor &x, const Factor &y, const Factor &z,
									   const Factor &im) const {
		for (size_t i = 0; i < h; ++i) {
			const V u = add(squeeze(a[i]), imm(3 * mod.p));
			const V d = read_times(a + i + 3 * h, z), v = read_times(a + i + h, y), c = read_times(a + i + 2 * h, x);
			const V s = add(u, c), t = sub(u, c), r = add(v, d), q = signed_times(sub(d, v), im);
			a[i] = add(s, r);
			a[i + h] = sub(s, r);
			a[i + 2 * h] = add(t, q);
			a[i + 3 * h] = sub(t, q);
		}
	}
	template <Mode mode = Mode::Both>
	[[gnu::noinline]] void pair(V *__restrict__ a, V *__restrict__ b, size_t h, size_t k) const {
		const auto x = get(root, k), y = get(root, 2 * k), z = get(cube, 2 * k), im = get(inv, 1);
		triple(a, h, x, y, z, im);
		if constexpr (mode == Mode::Both || mode == Mode::Keep) triple(b, h, x, y, z, im);
	}
	[[gnu::always_inline]] void bottom_inverse(V (&a)[4], size_t k) const {
		const auto x = get(inv, k), y = get(inv, 2 * k), z = Factor(inv[index(2 * k) + 1], inv[index(2 * k) + 9]);
		const V s = add(a[0], a[1]), t = add(a[2], a[3]);
		const V r = signed_times(sub(a[0], a[1]), y), q = signed_times(sub(a[2], a[3]), z);
		a[0] = squeeze(add(limit(s, p4()), limit(t, p4())));
		a[1] = signed_squeeze(add(r, q));
		a[2] = signed_times(sub(limit(s, p4()), limit(t, p4())), x);
		a[3] = signed_times(sub(r, q), x);
	}
	[[gnu::noinline]] void backward(V *__restrict__ a, size_t h, size_t k) const {
		const auto x = get(inv, k), y = get(inv, 2 * k), z = get(icube, 2 * k), im = get(inv, 1);
		for (size_t i = 0; i < h; ++i) {
			const V s = add(a[i], a[i + h]), t = add(a[i + 2 * h], a[i + 3 * h]);
			const V r = sub(a[i], a[i + h]), q = signed_times(sub(a[i + 2 * h], a[i + 3 * h]), im);
			a[i] = squeeze(add(add(s, t), p()));
			a[i + h] = signed_times(add(r, q), y);
			a[i + 2 * h] = signed_times(sub(s, t), x);
			a[i + 3 * h] = signed_times(sub(r, q), z);
		}
	}
	V squeeze(V x) const { return sub(x, prod(_mm256_srli_epi32(x, 29), p())); }
	struct alignas(64) Batch {
		W word[96];
	};
	template <Mode mode = Mode::Both>
	[[gnu::always_inline]] void prepare(Batch &dst, const V *__restrict__ a, V *__restrict__ b, size_t k) const {
		V f[4] = {a[0], a[1], a[2], a[3]}, g[4];
		if constexpr (mode != Mode::Square)
			for (int t = 0; t < 4; ++t) g[t] = b[t];
		const auto x = get(root, k), y = get(root, 2 * k), z = Factor(root[index(2 * k) + 1], root[index(2 * k) + 9]);
		forward(f, x, y, z);
		if constexpr (mode == Mode::Both || mode == Mode::Keep) forward(g, x, y, z);
#pragma GCC unroll 4
		for (int t = 0; t < 4; ++t) {
			const auto l = squeeze(f[t]);
			const auto r = mode == Mode::Square ? l : mode == Mode::Reuse ? g[t] : squeeze(g[t]);
			if constexpr (mode == Mode::Keep) b[t] = r;
			const auto w = times(f[t], t < 2 ? y : z);
			store(dst.word + 16 * t, (t & 1) ? sub(p(), w) : add(p(), w));
			store(dst.word + 16 * t + 8, l);
			store(dst.word + 64 + 8 * t, r);
		}
	}
	[[gnu::always_inline]] V leaf(const W *x, const W *y) const {
		V e, o, u0, v0, u1, v1, b0, b1, x0, x1;
		asm(R"(
vpbroadcastd 0(%[y]), %[b0]
vmovdqu 32(%[x]), %[x0]
vpmuludq 36(%[x]), %[b0], %[o]
vpmuludq %[x0], %[b0], %[e]
vpbroadcastd 4(%[y]), %[b1]
vmovdqu 28(%[x]), %[x1]
vpmuludq %[x0], %[b1], %[u1]
vpmuludq %[x1], %[b1], %[v1]
vpbroadcastd 8(%[y]), %[b0]
vmovdqu 24(%[x]), %[x0]
vpmuludq %[x1], %[b0], %[u0]
vpmuludq %[x0], %[b0], %[v0]
vpaddq %[u1], %[o], %[o]
vpaddq %[v1], %[e], %[e]
vpbroadcastd 12(%[y]), %[b1]
vmovdqu 20(%[x]), %[x1]
vpmuludq %[x0], %[b1], %[u1]
vpmuludq %[x1], %[b1], %[v1]
vpaddq %[u0], %[o], %[o]
vpaddq %[v0], %[e], %[e]
vpbroadcastd 16(%[y]), %[b0]
vmovdqu 16(%[x]), %[x0]
vpmuludq %[x1], %[b0], %[u0]
vpmuludq %[x0], %[b0], %[v0]
vpaddq %[u1], %[o], %[o]
vpaddq %[v1], %[e], %[e]
vpbroadcastd 20(%[y]), %[b1]
vmovdqu 12(%[x]), %[x1]
vpmuludq %[x0], %[b1], %[u1]
vpmuludq %[x1], %[b1], %[v1]
vpaddq %[u0], %[o], %[o]
vpaddq %[v0], %[e], %[e]
vpbroadcastd 24(%[y]), %[b0]
vmovdqu 8(%[x]), %[x0]
vpmuludq %[x1], %[b0], %[u0]
vpmuludq %[x0], %[b0], %[v0]
vpaddq %[u1], %[o], %[o]
vpaddq %[v1], %[e], %[e]
vpbroadcastd 28(%[y]), %[b1]
vpmuludq %[x0], %[b1], %[u1]
vpmuludq 4(%[x]), %[b1], %[v1]
vpaddq %[u0], %[o], %[o]
vpaddq %[v0], %[e], %[e]
vpaddq %[u1], %[o], %[o]
vpaddq %[v1], %[e], %[e]
vpmuludq %[ni], %[e], %[u0]
vpmuludq %[ni], %[o], %[u1]
vpmuludq %[p], %[u0], %[u0]
vpmuludq %[p], %[u1], %[u1]
vpaddq %[u0], %[e], %[e]
vpaddq %[u1], %[o], %[o]
vpsrlq $32, %[e], %[e]
vpblendd $0xaa, %[o], %[e], %[e]
)"
			: [e] "=&x"(e), [o] "=&x"(o), [u0] "=&x"(u0), [v0] "=&x"(v0), [u1] "=&x"(u1), [v1] "=&x"(v1), [b0] "=&x"(b0),
			  [b1] "=&x"(b1), [x0] "=&x"(x0), [x1] "=&x"(x1)
			: [x] "r"(x), [y] "r"(y), "m"(*reinterpret_cast<const W(*)[17]>(x)),
			  "m"(*reinterpret_cast<const W(*)[8]>(y)), [ni] "x"(imm(mod.p - 2)), [p] "x"(p()));
		return e;
	}
	template <Mode mode = Mode::Both>
	[[gnu::noinline]] void bottom(V *__restrict__ a, V *__restrict__ b, size_t len, size_t k) const {
		Batch buf[2];
		prepare<mode>(buf[0], a, b, k);
		for (size_t i = 0; i < len; i += 4, ++k) {
			auto j = i / 4 % 2;
			if (i + 4 < len) prepare<mode>(buf[1 - j], a + i + 4, b + i + 4, k + 1);
			V v[4];
#pragma GCC unroll 4
			for (int t = 0; t < 4; ++t) v[t] = leaf(buf[j].word + 16 * t, buf[j].word + 64 + 8 * t);
			bottom_inverse(v, k);
			for (int t = 0; t < 4; ++t) a[i + t] = v[t];
		}
	}
	template <size_t H, Mode mode = Mode::Both>
	[[gnu::always_inline]] void tile(V *__restrict__ a, V *__restrict__ b, size_t k) const {
		for (size_t j = 0, g = k * (64 / H); j < 256; j += 4 * H, ++g) pair<mode>(a + j, b + j, H, g);
		if constexpr (H > 4) tile<H / 4, mode>(a, b, k);
		else bottom<mode>(a, b, 256, k * 64);
		for (size_t j = 0, g = k * (64 / H); j < 256; j += 4 * H, ++g) backward(a + j, H, g);
	}
	template <Mode mode = Mode::Both>
	void visit(V *__restrict__ a, V *__restrict__ b, size_t n, size_t k) const {
		if (n == 256) return tile<64, mode>(a, b, k);
		const auto h = n / 4;
		if (!k) {
			unit(a, h);
			if constexpr (mode == Mode::Both || mode == Mode::Keep) unit(b, h);
		} else pair<mode>(a, b, h, k);
		for (size_t j = 0; j < 4; ++j) visit<mode>(a + j * h, b + j * h, h, 4 * k + j);
		backward(a, h, k);
	}
	V input(const U *ptr) const {
		const auto l = load(ptr), r = load(ptr + 4);
		const auto invp = imm(2 - mod.p);
		const auto x = blend(mul(prod(l, invp), p()), mul(prod(r, invp), p()));
		const auto h = blend(l, r);
		const auto y = sub(h, prod(_mm256_srai_epi32(h, 29), p()));
		const auto v = diff(y, x);
		return permute(v);
	}
	template <size_t Keep = 8>
	void split(const U *src, V *__restrict__ a, size_t h) const {
		const auto x = get(root, 1), y = get(root, 2), z = get(root, 3);
		for (size_t j = 0; j < h; ++j) {
			const V u = input(src + 8 * j), v = input(src + 8 * (j + h)), c = input(src + 8 * (j + 2 * h)),
					d = input(src + 8 * (j + 3 * h));
			const V s = limit(add(u, c), p4()), t = sub(add(u, p4()), c), r = limit(add(v, d), p4()),
					q = times(sub(add(v, p4()), d), x);
			a[j] = add(s, r);
			a[j + h] = sub(add(s, p4()), r);
			a[j + 2 * h] = add(t, q);
			a[j + 3 * h] = sub(t, q);
			V f[4] = {u, v, c, d};
			forward<true>(f, x, y, z);
			for (size_t i = 0; i < Keep - 4; ++i) a[j + (i + 4) * h] = f[i];
		}
	}
	V permute(V a) const { return _mm256_permutevar8x32_epi32(a, _mm256_setr_epi32(0, 2, 4, 6, 1, 3, 5, 7)); }
	template <size_t Keep = 8>
	void split_full(const U *src, V *__restrict__ a, size_t h) const {
		const auto one = get(root, 0), x = get(root, 1), y = get(root, 2), z = get(root, 3);
		for (size_t j = 0; j < h; ++j) {
			V lo[4], hi[4];
			for (int i = 0; i < 4; ++i) {
				const V u = input(src + 8 * (j + i * h)), v = input(src + 8 * (j + (i + 4) * h));
				lo[i] = limit(add(u, v), p4());
				hi[i] = limit(sub(add(u, p4()), v), p4());
			}
			forward<true>(lo, one, one, x);
			forward<true>(hi, x, y, z);
			for (int i = 0; i < 4; ++i) {
				a[j + i * h] = lo[i];
				if (i + 4 < int(Keep)) a[j + (i + 4) * h] = hi[i];
			}
		}
	}
	template <size_t Keep>
	void merge_cut(V *__restrict__ a, size_t h) const {
		static_assert(Keep >= 5 && Keep <= 7);
		const auto s = mod.times(mod.scale, mod.p - (mod.p - 1) / (8 * h));
		auto ir = [&](size_t k) { return W(int(inv[k]) < 0 ? inv[k] + mod.p : inv[k]); };
		const Factor scale(mod, s), zi(mod, mod.times(ir(1), s)), yi(mod, mod.times(ir(2), s)), wi(mod, mod.times(ir(3), s)),
			ix(mod, ir(1));
		const Factor ex(mod, root[1]), ey(mod, root[2]), ez(mod, root[3]);
		const Factor ny(mod, mod.p - root[2]), nz(mod, mod.p - root[3]), s4(mod, mod.times(4, s));
		for (size_t j = 0; j < h; ++j) {
			V d[8];
			for (size_t i = 0; i < Keep / 2; ++i) {
				d[2 * i] = add(p(), add(a[j + 2 * i * h], a[j + (2 * i + 1) * h]));
				d[2 * i + 1] = diff(a[j + 2 * i * h], a[j + (2 * i + 1) * h]);
			}
			const V u = times(d[0], scale), v = times(d[2], scale);
			const V x = times(d[1], scale), y = times(d[3], zi);
			const V lo[] = {add(u, v), add(x, y), diff(u, v), diff(x, y)};
			V hi[] = {lo[0], lo[1], lo[2], lo[3]};
			if constexpr (Keep == 5) {
				const V v4 = times(add(a[j + 4 * h], p()), s4);
				hi[0] = limit(add(add(v4, times(lo[1], ny)), add(times(lo[2], ix), times(lo[3], nz))), p4());
			} else if constexpr (Keep == 6) {
				hi[0] = add(times(add(d[4], d[4]), scale), times(lo[2], ix));
				hi[1] = add(times(add(d[5], d[5]), yi), times(lo[3], ix));
			} else {
				if constexpr (Keep == 7) {
					d[7] = limit(add(add(times(d[1], ey), times(d[3], ez)), times(d[5], ex)), p4());
					d[6] = limit(sub(add(add(a[j + 6 * h], a[j + 6 * h]), p4()), limit(d[7], p2())), p4());
				}
				const V g = times(d[5], yi), t = times(d[7], wi);
				hi[0] = times(add(d[4], d[6]), scale);
				hi[1] = add(g, t);
				hi[2] = times(sub(add(d[4], p4()), d[6]), zi);
			}
#pragma GCC unroll 4
			for (size_t i = 0; i < 4; ++i) {
				a[j + i * h] = sub(add(lo[i], hi[i]), p4());
				if (i + 4 < Keep) a[j + (i + 4) * h] = sub(lo[i], hi[i]);
			}
		}
	}
	void merge(V *__restrict__ a, size_t h) const {
		const auto s = mod.times(mod.scale, mod.p - (mod.p - 1) / (8 * h));
		auto ir = [&](size_t k) { return W(int(inv[k]) < 0 ? inv[k] + mod.p : inv[k]); };
		const Factor scale(mod, s), zi(mod, mod.times(ir(1), s)), yi(mod, mod.times(ir(2), s)), wi(mod, mod.times(ir(3), s)),
			ix(mod, ir(1));
		for (size_t j = 0; j < h; ++j) {
			V d[8];
			for (int i = 0; i < 4; ++i) {
				d[2 * i] = add(p(), add(a[j + 2 * i * h], a[j + (2 * i + 1) * h]));
				d[2 * i + 1] = diff(a[j + 2 * i * h], a[j + (2 * i + 1) * h]);
			}
			const V u = times(d[0], scale), v = times(d[2], scale);
			const V x = times(d[1], scale), y = times(d[3], zi);
			const V l = times(add(d[4], d[6]), scale), r = times(sub(add(d[4], p4()), d[6]), zi);
			const V g = times(d[5], yi), t = times(d[7], wi);
			V lo[] = {add(u, v), add(x, y), diff(u, v), diff(x, y)};
			V hi[] = {l, add(g, t), r, times(diff(g, t), ix)};
#pragma GCC unroll 4
			for (int i = 0; i < 4; ++i) {
				a[j + i * h] = sub(add(lo[i], hi[i]), p4());
				a[j + (i + 4) * h] = sub(lo[i], hi[i]);
			}
		}
	}
	template <size_t Keep = 4>
	void split_four(const U *in, V *__restrict__ a, size_t h, bool full) const {
		const auto x = get(root, 1);
		if (full) {
			const auto one = get(root, 0);
			for (size_t j = 0; j < h; ++j) {
				V f[4];
				for (int i = 0; i < 4; ++i) f[i] = input(in + 8 * (j + i * h));
				forward<true>(f, one, one, x);
				for (size_t i = 0; i < Keep; ++i) a[j + i * h] = f[i];
			}
		} else {
			for (size_t j = 0; j < h; ++j) {
				const V u = input(in + 8 * j), v = input(in + 8 * (j + h));
				const V w = times(v, x), t = add(u, p());
				a[j] = add(u, v);
				a[j + h] = sub(add(u, p4()), v);
				a[j + 2 * h] = add(t, w);
				if constexpr (Keep == 4) a[j + 3 * h] = sub(t, w);
			}
		}
	}
	template <bool three = false>
	void merge_four(V *__restrict__ a, size_t h) const {
		const W s = mod.times(mod.scale, mod.p - (mod.p - 1) / (4 * h));
		const Factor scale(mod, s), rotation(mod, mod.times(mod.p - root[1], s));
		const Factor x(mod, root[1]);
		for (size_t j = 0; j < h; ++j) {
			const V u = add(p(), add(a[j], a[j + h])), d = diff(a[j], a[j + h]);
			const V v = three ? limit(sub(add(add(a[j + 2 * h], a[j + 2 * h]), p4()), times(d, x)), p4())
							  : add(p(), add(a[j + 2 * h], a[j + 3 * h]));
			const V r = times(d, scale), q = three ? r : times(diff(a[j + 2 * h], a[j + 3 * h]), rotation);
			a[j] = times(add(u, v), scale);
			a[j + h] = add(r, q);
			a[j + 2 * h] = times(sub(add(u, p4()), v), scale);
			if constexpr (!three) a[j + 3 * h] = sub(r, q);
		}
	}
	static size_t extent(size_t n, size_t count) {
		const size_t parts = std::countr_zero(n) % 2 ? 4 : 8;
		const size_t h = n / parts;
		if (count >= n) return n;
		const size_t keep = (count + h - 1) / h;
		return keep > parts / 2 ? keep * h : n / 2 + h;
	}
	template <size_t Keep, Mode mode>
	void run_parts(const U *left, const U *right, W *out, V *b, size_t n, bool full, bool second) const {
		auto *a = reinterpret_cast<V *>(out);
		const auto h = n / (Keep > 4 ? 64 : 32);
		auto top = [&](const U *input, V *work, bool all) {
			if constexpr (Keep <= 4) split_four<Keep>(input, work, h, all);
			else if (all) split_full<Keep>(input, work, h);
			else split<Keep>(input, work, h);
		};
		top(left, a, full);
		if constexpr (mode == Mode::Both) top(right, b, second);
		for (size_t i = 0; i < Keep; ++i) visit<mode>(a + i * h, b + i * h, h, i);
		if constexpr (Keep <= 4) merge_four<Keep == 3>(a, h);
		else if constexpr (Keep == 8) merge(a, h);
		else merge_cut<Keep>(a, h);
	}
	template <Mode mode>
	[[gnu::noinline]] void truncated(const U *left, const U *right, W *out, V *b, size_t n, bool full, bool second,
									 size_t used) const {
		if (std::countr_zero(n) % 2) return run_parts<3, mode>(left, right, out, b, n, full, second);
		if (used <= 5 * n / 8) return run_parts<5, mode>(left, right, out, b, n, full, second);
		if (used <= 3 * n / 4) return run_parts<6, mode>(left, right, out, b, n, full, second);
		run_parts<7, mode>(left, right, out, b, n, full, second);
	}
	template <Mode mode = Mode::Both>
	void run(const U *left, const U *right, W *out, V *b, size_t n, bool full, bool second, size_t used = 0) const {
		if constexpr (mode == Mode::Both || mode == Mode::Square)
			if (used && used < n) return truncated<mode>(left, right, out, b, n, full, second, used);
		if (std::countr_zero(n) % 2) return run_parts<4, mode>(left, right, out, b, n, full, second);
		run_parts<8, mode>(left, right, out, b, n, full, second);
	}
};
}
#pragma GCC pop_options
#endif
#endif
