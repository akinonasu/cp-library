#ifndef CP_COMPONENTS_FPS_COMPOSE_BLOCKED_HPP
#define CP_COMPONENTS_FPS_COMPOSE_BLOCKED_HPP

#include "fps_composition_common.hpp"

#if CP_GCC_LINUX64
#pragma GCC push_options
_Pragma("GCC target(\"avx2\")")
#pragma GCC optimize("O3")

namespace fps_detail::composition_poly {
namespace detail {
inline size_t compose_length(size_t n) {
	return std::bit_ceil(std::max<size_t>(n, 256));
}

inline void compose_direct(ConstWords f, ConstWords g, Words h) {
	const size_t n = h.size();
	std::fill(h.begin(), h.end(), 0);
	for (size_t i = std::min(f.size(), n); i-- > 0;) {
		for (size_t k = n; k-- > 1;) {
			std::uint64_t sum = 0;
			for (size_t j = 1; j <= k && j < g.size(); ++j) sum += std::uint64_t(g[j]) * h[k - j] % kP;
			h[k] = Word(sum % kP);
		}
		h[0] = f[i];
	}
}

inline void spread(Vec x, Vec (&out)[2]) {
	out[0] = _mm256_cvtepu32_epi64(_mm256_castsi256_si128(x));
	out[1] = _mm256_cvtepu32_epi64(_mm256_extracti128_si256(x, 1));
}

struct CompositionBottom {
	static constexpr bool kForward = false, kInverse = true;
	const Tables* tables;
	const Word *f, *q;

	[[gnu::always_inline]] static Vec coefficient(const Vec (&a)[4], const Vec (&b)[4], const Vec (&z)[8], int k, int parity) {
		Vec s = product(a[0], z[2 * k + parity]);
#pragma GCC unroll 3
		for (int j = 1; j < 4; ++j) s = plus(s, product(j <= k ? a[j] : b[j], z[2 * ((k - j + 4) % 4) + parity]));
		return s;
	}

	[[gnu::always_inline]] static void leaf(const Vec (&p)[4], const Vec (&wp)[4], const Vec (&c)[8], Vec* out) {
		Vec p2[4], wp2[4], c2[8];
		odd_lanes(p, p2), odd_lanes(c, c2);
		for (int i = 1; i < 4; ++i) wp2[i] = _mm256_srli_epi64(wp[i], 32);
#pragma GCC unroll 2
		for (int parity = 0; parity < 2; ++parity)
#pragma GCC unroll 4
			for (int k = 0; k < 4; ++k)
				out[2 * k + parity] = reduce_sums(coefficient(p, wp, c, k, parity), coefficient(p2, wp2, c2, k, parity));
	}

	template <class Scale>
	[[gnu::always_inline]] static void pair(const Vec* x, const Scale& s, const Vec* q, size_t step, Vec* ra, Vec* rb) {
		Vec a[4], b[4], wa[4], wb[4], c[8];
#pragma GCC unroll 4
		for (int i = 0; i < 4; ++i) {
			const Vec u = low(x[i]), t = times(x[i + 4], s);
			a[i] = canonical(add(u, t)), b[i] = canonical(diff(u, t));
		}
		for (int i = 1; i < 4; ++i) wa[i] = reduce(times(a[i], s), kP);
		for (int i = 0; i < 8; ++i) c[i] = q[step * i];
		leaf(a, wa, c, ra);
		for (int i = 0; i < 8; ++i) c[i] = q[step * i + (step == 1 ? 8 : 1)];
		for (int i = 1; i < 4; ++i) wb[i] = _mm256_sub_epi32(broadcast(kP), reduce(times(b[i], s), kP));
		leaf(b, wb, c, rb);
	}

	[[gnu::flatten]] void products(size_t p, Vec (&r)[16]) const {
		Vec x[8], ra[8], rb[8];
		std::memcpy(x, f + 8 * p, sizeof(x));
		transpose(x);
		pair(x, entries(tables->roots, p), reinterpret_cast<const Vec*>(q + 16 * p), 2, ra, rb);
		transpose(ra), transpose(rb);
#pragma GCC unroll 8
		for (int i = 0; i < 8; ++i) r[2 * i] = ra[i], r[2 * i + 1] = rb[i];
	}

	[[gnu::always_inline]] static void finish(const Tables& tables, const Vec (&r)[16], size_t g, Word* out) {
#pragma GCC unroll 4
		for (int i = 0; i < 4; ++i) {
			Vec f[4] = {r[4 * i], r[4 * i + 1], r[4 * i + 2], r[4 * i + 3]};
			inverse_h1(f, Group(tables.inverse_roots, g + i));
#pragma GCC unroll 4
			for (int t = 0; t < 4; ++t) store(out + 32 * i + 8 * t, f[t]);
		}
	}

	void operator()(Word* out, size_t count, size_t first) const {
		for (size_t j = 0; j < count; j += 4, out += 128) {
			Vec r[16];
			products(2 * (first + j), r);
			finish(*tables, r, first + j, out);
		}
	}
};

struct CompositionSumBottom {
	static constexpr bool kForward = false, kInverse = true;
	CompositionBottom terms[2];

	void operator()(Word* out, size_t count, size_t first) const {
		for (size_t j = 0; j < count; j += 4, out += 128) {
			Vec r[16], r2[16];
			terms[0].products(2 * (first + j), r);
			terms[1].products(2 * (first + j), r2);
#pragma GCC unroll 16
			for (int i = 0; i < 16; ++i) r[i] = low(add(r[i], r2[i]));
			CompositionBottom::finish(*terms[0].tables, r, first + j, out);
		}
	}
};

struct Levels {
	size_t m;
	int lg;
	Tables tables;
	Words transforms;

	static int first_compact(size_t m) { return m > (size_t(1) << 21) ? 4 : std::countr_zero(m) - 5; }

	static size_t middle_offset(size_t m, int s) {
		const int cut = std::min(s, first_compact(m));
		return first_two(m) + size_t(cut - 2) * Arena::footprint(4 * m) + size_t(s - cut) * Arena::footprint(m);
	}

	Words initial() const { return transforms.first(2 * m); }
	Words first() const { return transforms.subspan(Arena::footprint(2 * m), 2 * Arena::footprint(m)); }
	Words first_transform(size_t i) const { return first().subspan(i * Arena::footprint(m), m); }
	Words first_scratch() const { return transforms.subspan(first_two(m) + Arena::footprint(4 * m), 4 * m); }
	Words last_scratch() const { return transforms.subspan(first_two(m), 4 * m); }
	Words middle(int s) const {
		const size_t offset = middle_offset(m, s);
		return transforms.subspan(offset, s >= first_compact(m) ? m : 4 * m);
	}
	static size_t tail_words(size_t m, size_t length = 2) {
		size_t total = 0;
		for (size_t width = 32; width > length; width /= 2) total += 2 * m - 2 * m / width;
		return total;
	}
	static size_t middle_end(size_t m) { return middle_offset(m, std::countr_zero(m) - 5); }
	Words short_level(size_t length) const {
		return transforms.subspan(middle_end(m) + tail_words(m, length), 2 * m - 2 * m / length);
	}
	Word middle_scale() const {
		Word scale = 1;
		for (int i = lg - 2; i >= 6; --i)
			scale = blocked_ntt::detail::multiply_mod(graeffe_scale(i), blocked_ntt::detail::multiply_mod(scale, scale));
		return scale;
	}

	Words row_scratch() const { return transforms.subspan(middle_end(m), 3 * m); }
	Words work() const { return transforms.subspan(middle_end(m) + tail_words(m)); }
	static size_t shared_words(size_t m) { return Carve::words(storage(m)); }

	static size_t first_two(size_t m) { return Arena::footprint(2 * m) + 2 * Arena::footprint(m); }

	static size_t storage(size_t m) { return middle_end(m) + tail_words(m) + 3 * Arena::footprint(m); }

	static size_t scratch(size_t m) { return Arena::footprint(Tables::words(m)) + shared_words(m); }

	Levels(size_t size, Words scratch, const Transform* shared = nullptr)
		: m(size), lg(std::countr_zero(size)), tables(scratch.first(Tables::words(size)), size, shared) {
		Carve carve(shared && shared->lg_max() >= lg + 2 ? scratch : scratch.subspan(Arena::footprint(Tables::words(size))));
		transforms = carve.take(storage(m));
	}
};

inline void first_level(const Transform& t, ConstWords g, Levels& levels) {
	const size_t m = levels.m, h = m / 2, quarter = m / 4;
	const Tables& tables = levels.tables;
	const ConstWords v = levels.first_scratch().first(h);
	const Words t1 = levels.first_transform(0), t2 = levels.first_transform(1);
	const size_t even = std::max<size_t>(std::min(h, (g.size() + 1) / 2), 1);
	size_t j = 0;
	for (; j + 8 <= even && 2 * j + 16 <= g.size(); j += 8) {
		const Vec x = even_lanes(_mm256_loadu_si256(reinterpret_cast<const Vec*>(g.data() + 2 * j)),
								 _mm256_loadu_si256(reinterpret_cast<const Vec*>(g.data() + 2 * j + 8)));
		store(t1.data() + j, negate(twice_mod(x)));
	}
	for (; j < even; ++j) t1[j] = minus_twice(g[2 * j]);
	t1[0] = 0;
	std::fill(t1.begin() + std::ptrdiff_t(even), t1.begin() + std::ptrdiff_t(h), 0);
	const Words q = levels.work().first(m);
	for (size_t i = 0; i < quarter; i += 8)
		store(q.data() + quarter + i, twice_mod(even_lanes(load(t1.data() + 2 * i), load(t1.data() + 2 * i + 8))));
	t.forward(t1.first(h), 0, t1);
	t.forward(v, 0, t2);
	Word* out[3];
	for (size_t i = 0; i < 3; ++i) out[i] = levels.first_scratch().data() + Arena::footprint(m) + i * Arena::footprint(h);
	const FirstLevelProducts<false> products{&tables, t1.data(), t2.data(), nullptr, {out[0], out[1], out[2]}};
	for (size_t k = 0; k < m / 16; k += 8) products.pairs(k);
	for (Word* x : out)
		inverse_with(Words(x, h), tables, InverseBottom{tables.inverse_roots, x}, graeffe_scale(levels.lg - 1), Half::kLower);
	for (size_t i = 0; i < quarter; i += 8) {
		const Vec v2 = twice_mod(even_lanes(load(v.data() + 2 * i), load(v.data() + 2 * i + 8)));
		store(q.data() + i, load(out[1] + i));
		store(q.data() + 2 * quarter + i, reduce(add(v2, load(out[0] + i)), kP));
		store(q.data() + 3 * quarter + i, twice_mod(load(out[2] + i)));
	}
	++q[0];
}

inline void first_level_transposed(const Transform& t, const Levels& levels, ConstWords in, Words out) {
	const size_t m = levels.m, h = m / 2, quarter = m / 4;
	const Tables& tables = levels.tables;
	const auto row = [&](size_t k) { return in.subspan(k * quarter, quarter); };
	Words tp[3];
	for (size_t k = 0; k < 3; ++k) {
		tp[k] = out.subspan(k * Arena::footprint(h), h);
		t.forward(row(k), 0, tp[k]);
	}
	const Word *q1 = levels.first_transform(0).data(), *q2 = levels.first_transform(1).data();
	const auto term = [&](size_t k, const Word* q) { return CompositionBottom{&tables, tp[k].data(), q}; };
	for (size_t r = 2; r < 4; ++r) {
		const Words result = out.subspan(r * m, m);
		inverse_with(result, tables, CompositionSumBottom{{term(r - 1, q1), term(r - 2, q2)}}, kInverseScales[1][levels.lg],
					 Half::kLower);
		const ConstWords add_row = row(r);
		for (size_t i = 0; i < quarter; i += 8) {
			Vec x[2];
			spread(load(add_row.data() + i), x);
			store(result.data() + 2 * i, reduce(add(load(result.data() + 2 * i), x[0]), kP));
			store(result.data() + 2 * i + 8, reduce(add(load(result.data() + 2 * i + 8), x[1]), kP));
		}
	}
}

template <bool inverse>
inline void row_stage(Vec* a, size_t n, size_t h, size_t start, const Word* table) {
	if (h == 4) return blocked_ntt::kernels::stage4<inverse>(a, n / 16, table, start);
	size_t i = 0;
	if (!start) {
		blocked_ntt::kernels::radix4<inverse, true>(a, h, table, table);
		i = 4 * h;
		++start;
	}
	for (size_t k = start; i < n; i += 4 * h, ++k)
		blocked_ntt::kernels::radix4<inverse, false>(a + i, h, table + slot(k), table + slot(2 * k));
}

template <bool inverse>
inline void y_transform(Words a, size_t width, const Word* table) {
	const size_t n = a.size() / 8, w = width / 8;
	auto* v = reinterpret_cast<Vec*>(a.data());
	const bool split = std::countr_zero(n / w) % 2;
	const size_t rows = split ? n / 2 : n;
	if constexpr (inverse) {
		for (size_t h = w; h < rows; h *= 4) row_stage<true>(v, n, h, 0, table);
	}
	if (split) {
		for (size_t i = 0; i < rows; ++i) {
			const Vec x = v[i], y = v[i + rows];
			v[i] = low(add(x, y)), v[i + rows] = low_difference(x, y);
		}
	}
	if constexpr (!inverse) {
		for (size_t h = rows / 4; h >= w; h /= 4) row_stage<false>(v, n, h, 0, table);
	}
}

template <bool graeffe, size_t rows = 1>
inline void x_forward(const Tables& t, ConstWords src, Words out, Word* next) {
	const size_t n = out.size() / 8;
	auto* v = reinterpret_cast<Vec*>(out.data());
	const auto* from = reinterpret_cast<const Vec*>(src.data());
	const bool split = std::countr_zero(n / rows) % 2;
	if (split) {
		const size_t h = n / 8;
		const Group g(t.roots, 1);
		const Factor& z = g.x;
		for (size_t i = 0; i < h; ++i) {
			const Vec a = low(from[i]), b = low(from[h + i]), c = low(from[2 * h + i]), d = low(from[3 * h + i]);
			const Vec ac = low(add(a, c)), diff_ac = low_difference(a, c);
			const Vec bd = low(add(b, d)), diff_bd = times(diff(b, d), z);
			v[i] = add(ac, bd), v[i + h] = diff(ac, bd);
			v[i + 2 * h] = add(diff_ac, diff_bd), v[i + 3 * h] = diff(diff_ac, diff_bd);
			const Vec zc = times(c, z), zd = times(d, z);
			const Vec ae = low(add(a, zc)), diff_ae = low_difference(a, zc);
			const Vec bf = times(add(b, zd), g.y), diff_bf = times(diff(b, zd), g.z);
			v[i + 4 * h] = add(ae, bf), v[i + 5 * h] = diff(ae, bf);
			v[i + 6 * h] = add(diff_ae, diff_bf), v[i + 7 * h] = diff(diff_ae, diff_bf);
		}
		if (h == 1) return;
	} else {
		const size_t h = n / 4;
		const Factor z = entry(t.roots, 1);
		for (size_t i = 0; i < h; ++i) {
			const Vec x = low(from[i]), y = from[h + i], yb = low(y), zb = times(y, z);
			v[i] = add(x, yb), v[i + h] = diff(x, yb);
			v[i + 2 * h] = add(x, zb), v[i + 3 * h] = diff(x, zb);
		}
	}
	const size_t left = split ? n / 8 : n / 4;
	if constexpr (rows == 8) {
		for (size_t h = left / 4; h >= 8; h /= 4) row_stage<false>(v, n, h, 0, t.roots);
		return;
	}
	for (size_t h = left / 4; h >= 4; h /= 4) row_stage<false>(v, n, h, 0, t.roots);
	if constexpr (graeffe) {
		if (!next) {
			ForwardBottom{t.roots}(out.data(), n / 4, 0);
			for (size_t i = 0; i < out.size(); i += 128)
				for (size_t j = 0; j < 16; j += 8) {
					Vec c[8];
					Word* const a = out.data() + i + j;
					load_leaves(a, c);
					save_leaves(a, c);
				}
			return;
		}
		const LevelBottom<true> level{&t, next};
		for (size_t i = 0; i < n; i += 128) level(out.data() + 8 * i, std::min(n - i, size_t(128)) / 4, i / 4);
	} else row_stage<false>(v, n, 1, 0, t.roots);
}

template <bool graeffe, size_t rows = 1>
inline void x_inverse(const Tables& t, Words a, Words dst, const CompositionBottom& op) {
	const size_t n = a.size() / 8;
	auto* v = reinterpret_cast<Vec*>(a.data());
	auto* out = reinterpret_cast<Vec*>(dst.data());
	if constexpr (rows == 1) {
		if constexpr (graeffe) row_stage<true>(v, n, 1, 0, t.inverse_roots);
		else op(a.data(), n / 4, 0);
	}
	for (size_t h = rows == 1 ? 4 : 8; h * 4 < n; h *= 4) row_stage<true>(v, n, h, 0, t.inverse_roots);
	if (std::countr_zero(n / rows) % 2) {
		for (size_t i = 0; i < n / 2; ++i) out[i] = low(add(v[i], v[i + n / 2]));
	} else {
		const size_t h = n / 4;
		const Factor z = entry(t.inverse_roots, 1);
		for (size_t i = 0; i < h; ++i) {
			const Vec x0 = v[i], x1 = v[i + h], x2 = v[i + 2 * h], x3 = v[i + 3 * h];
			const Vec u = low(add(x0, x1)), v2 = low(add(x2, x3));
			out[i] = low(add(u, v2));
			out[i + h] = low(add(low_difference(x0, x1), times(diff(x2, x3), z)));
		}
	}
}

inline void y_scale(Words a, Word x) {
	const Factor f(x);
	for (size_t i = 0; i < a.size(); i += 8) store(a.data() + i, reduce(times(load(a.data() + i), f), kP));
}

template <bool reverse>
inline void shift_y(Words a, size_t width, const Tables& tables, size_t constant_width = 8) {
	const size_t n = a.size() / 8, w = width / 8;
	auto* v = reinterpret_cast<Vec*>(a.data());
	const bool split = std::countr_zero(n / w) % 2;
	const size_t h = n / (split ? 2 : 4);
	const auto* t = reverse ? tables.inverse_roots : tables.roots;
	for (size_t j = w; j < h; j *= 4) row_stage<true>(v, n, j, reverse ? n / (4 * j) : 0, tables.inverse_roots);
	const int lg = std::countr_zero(n / w) + (constant_width == 4);
	const Word s = reverse ? kP - kInverseScales[0][lg + 3] : kInverseScales[0][lg + 3];
	const Factor scale(s), angle(blocked_ntt::detail::multiply_mod(s, t[1]));
	const auto adjust = [=](Vec x, size_t i) __attribute__((target("avx2"))) {
		if (reverse || i >= w) return x;
		Vec neg = low_difference(_mm256_setzero_si256(), x);
		if (!i) neg = _mm256_blend_epi32(neg, x, 1);
		return constant_width == 4 ? _mm256_blend_epi32(x, neg, 0x0f) : neg;
	};
	if (split) {
		for (size_t i = 0; i < h; ++i) {
			const Vec x = v[i], y = v[i + h];
			const Vec u = adjust(times(add(x, y), scale), i);
			const Vec z = times(diff(x, y), angle);
			v[i] = add(u, z), v[i + h] = diff(u, z);
		}
	} else {
		const Word c = blocked_ntt::detail::multiply_mod(1 + t[1], t[2]);
		const Factor mix(blocked_ntt::detail::multiply_mod(s, c));
		for (size_t i = 0; i < h; ++i) {
			const Vec x = v[i], y = v[i + h], z = v[i + 2 * h], d = v[i + 3 * h];
			const Vec u = low(add(x, y)), v2 = low(add(z, d)), b = low_difference(x, y), e = low_difference(z, d);
			const Vec sum = adjust(times(add(u, v2), scale), i);
			const Vec t0 = times(diff(u, v2), angle), j = low(add(sum, t0)), k = low_difference(sum, t0);
			const Vec l = times(reverse ? add(b, e) : diff(b, e), mix), r = times(reverse ? diff(e, b) : add(b, e), mix);
			v[i] = add(j, l), v[i + h] = diff(j, l);
			v[i + 2 * h] = add(k, r), v[i + 3 * h] = diff(k, r);
		}
	}
	for (size_t j = h / 4; j >= w; j /= 4) row_stage<false>(v, n, j, reverse ? 0 : n / (4 * j), tables.roots);
}

template <int width, bool inverse>
inline void small_stage(Words a, size_t start, const Word* table) {
	auto* v = reinterpret_cast<Vec*>(a.data());
	for (size_t i = 0; i < a.size() / 8; ++i) {
		const Word* e = table + slot(start + i * (4 / width));
		Vec x, y, w, q;
		if constexpr (width == 4) {
			x = _mm256_permute2x128_si256(v[i], v[i], 0);
			y = _mm256_permute2x128_si256(v[i], v[i], 0x11);
			w = broadcast(e[0]), q = broadcast(e[8]);
		} else if constexpr (width == 2) {
			x = _mm256_permute4x64_epi64(v[i], 0xa0);
			y = _mm256_permute4x64_epi64(v[i], 0xf5);
			w = _mm256_set_m128i(_mm_set1_epi32(e[1]), _mm_set1_epi32(e[0]));
			q = _mm256_set_m128i(_mm_set1_epi32(e[9]), _mm_set1_epi32(e[8]));
		} else {
			x = _mm256_shuffle_epi32(v[i], 0xa0);
			y = _mm256_shuffle_epi32(v[i], 0xf5);
			const auto lanes = _mm256_setr_epi32(0, 0, 1, 1, 2, 2, 3, 3);
			w = _mm256_permutevar8x32_epi32(_mm256_broadcastsi128_si256(_mm_load_si128(reinterpret_cast<const __m128i*>(e))), lanes);
			q = _mm256_permutevar8x32_epi32(_mm256_broadcastsi128_si256(_mm_load_si128(reinterpret_cast<const __m128i*>(e + 8))), lanes);
		}
		constexpr int mask = width == 4 ? 0xf0 : width == 2 ? 0xcc : 0xaa;
		if constexpr (inverse) v[i] = _mm256_blend_epi32(low(add(x, y)), mint_detail::Ops::fixed_mul8(diff(x, y), w, q), mask);
		else {
			x = low(x);
			const Vec z = mint_detail::Ops::fixed_mul8(y, w, q);
			v[i] = _mm256_blend_epi32(add(x, z), diff(x, z), mask);
		}
	}
}

template <int length, bool reverse>
inline void short_shift(Words a, const Tables& t) {
	if constexpr (length == 4) small_stage<4, true>(a, reverse ? a.size() / 8 : 0, t.inverse_roots);
	shift_y<reverse>(a, length < 8 ? 8 : length, t, length);
	if constexpr (length == 4) small_stage<4, false>(a, reverse ? 0 : a.size() / 8, t.roots);
}

[[gnu::always_inline]] inline void unpack_four(const Word* a, Vec (&x)[4]) {
	Vec r[4];
	for (int i = 0; i < 4; ++i) r[i] = _mm256_permutevar8x32_epi32(load(a + 8 * i), _mm256_setr_epi32(0, 4, 1, 5, 2, 6, 3, 7));
	const Vec a0 = _mm256_unpacklo_epi64(r[0], r[1]), a1 = _mm256_unpacklo_epi64(r[2], r[3]);
	const Vec a2 = _mm256_unpackhi_epi64(r[0], r[1]), a3 = _mm256_unpackhi_epi64(r[2], r[3]);
	x[0] = _mm256_permute2x128_si256(a0, a1, 0x20), x[1] = _mm256_permute2x128_si256(a2, a3, 0x20);
	x[2] = _mm256_permute2x128_si256(a0, a1, 0x31), x[3] = _mm256_permute2x128_si256(a2, a3, 0x31);
}

[[gnu::always_inline]] inline void pack_four(Word* a, const Vec (&x)[4]) {
	const Vec a0 = _mm256_unpacklo_epi32(x[0], x[1]), a1 = _mm256_unpacklo_epi32(x[2], x[3]);
	const Vec a2 = _mm256_unpackhi_epi32(x[0], x[1]), a3 = _mm256_unpackhi_epi32(x[2], x[3]);
	const Vec b0 = _mm256_unpacklo_epi64(a0, a1), b1 = _mm256_unpackhi_epi64(a0, a1);
	const Vec b2 = _mm256_unpacklo_epi64(a2, a3), b3 = _mm256_unpackhi_epi64(a2, a3);
	store(a, _mm256_permute2x128_si256(b0, b1, 0x20)), store(a + 8, _mm256_permute2x128_si256(b2, b3, 0x20));
	store(a + 16, _mm256_permute2x128_si256(b0, b1, 0x31)), store(a + 24, _mm256_permute2x128_si256(b2, b3, 0x31));
}

template <bool unpack, bool sum = false>
[[gnu::always_inline]] inline void transpose_rows(const Word* src, Word* dst, size_t width, const Word* term = nullptr) {
	for (size_t i = 0; i < width; i += 8) {
		Vec a[8];
#pragma GCC unroll 8
		for (int j = 0; j < 8; ++j) a[j] = load(src + (unpack ? 8 * (i + j) : width * j + i));
		transpose(a);
#pragma GCC unroll 8
		for (int j = 0; j < 8; ++j) {
			const size_t k = unpack ? width * j + i : 8 * (i + j);
			if constexpr (sum) a[j] = low(add(load(term + k), low(a[j])));
			store(dst + k, a[j]);
		}
	}
}

template <size_t size>
[[gnu::always_inline]] inline void gather(const Word* p, Vec (&v)[size]) {
	if constexpr (size == 4) unpack_four(p, v);
	else transpose_rows<false>(p, reinterpret_cast<Word*>(v), size);
}

template <size_t size>
[[gnu::always_inline]] inline void scatter(Word* p, const Vec (&v)[size]) {
	if constexpr (size == 4) pack_four(p, v);
	else transpose_rows<true>(reinterpret_cast<const Word*>(v), p, size);
}

[[gnu::always_inline]] inline Vec bound_sum(Vec value) {
	const Vec mask = _mm256_cmpgt_epi64(_mm256_setzero_si256(), value);
	return minus(value, _mm256_and_si256(mask, _mm256_set1_epi64x(2LL * kP << 32)));
}

[[gnu::always_inline]] inline Vec dot_product(Vec even, Vec odd, int terms) {
	constexpr int limit = int((3ULL << 32) / kP);
	if (terms > limit) even = bound_sum(even), odd = bound_sum(odd);
	return reduce_sums(even, odd);
}

inline Vec halve(Vec x) {
	const Vec mask = _mm256_srai_epi32(_mm256_slli_epi32(x, 31), 31);
	return _mm256_srli_epi32(add(x, _mm256_and_si256(mask, broadcast(kP))), 1);
}

template <int length>
inline void short_build(const Levels& levels, Words s) {
	static_assert(length >= 4 && length <= 32 && std::has_single_bit(unsigned(length)));
	const size_t m = levels.m;
	const Tables& t = levels.tables;
	const Words lo = s.first(m), hi = s.subspan(m), save = levels.short_level(length);
	std::copy_n(lo.data(), m, hi.data());
	short_shift<length, false>(hi, t);
	const Factor scale(length == 32 ? 2 * kR : kR);
	for (size_t i = 0; i < 2 * m; i += 8 * length) {
		Vec a[length], b[length / 2];
		gather(s.data() + i, a);
		Vec negated[length];
		for (int k = 1; k < length; ++k) {
			a[k] = canonical(a[k]);
			negated[k] = k % 2 ? _mm256_sub_epi32(broadcast(kP), a[k]) : a[k];
			store(save.data() + (i - i / length) + 8 * (k - 1), negated[k]);
		}
		b[0] = broadcast(1);
#pragma GCC unroll 15
		for (int k = 1; k < length / 2; ++k) {
			Vec e = _mm256_setzero_si256(), o = e;
#pragma GCC unroll 15
			for (int l = 1; l <= k; ++l) {
				const Vec x = negated[l];
				Vec y = a[2 * k - l];
				if constexpr (length == 32) {
					if (l == k) y = halve(y);
				} else if (l != k) y = add(y, y);
				e = plus(e, product(x, y));
				o = plus(o, product(_mm256_srli_epi64(x, 32), _mm256_srli_epi64(y, 32)));
			}
			const Vec sum = dot_product(e, o, length == 32 ? k : 2 * k - 1);
			b[k] = canonical(add(times(sum, scale), twice_mod(a[2 * k])));
		}
		if constexpr (length >= 8) scatter(s.data() + i / 2, b);
		else {
			const Vec c = negate(b[1]);
			store(s.data() + i / 2, _mm256_permutevar8x32_epi32(c, _mm256_setr_epi32(0, 0, 1, 1, 2, 2, 3, 3)));
			store(s.data() + i / 2 + 8, _mm256_permutevar8x32_epi32(c, _mm256_setr_epi32(4, 4, 5, 5, 6, 6, 7, 7)));
		}
	}
}

inline void build_tail(const Transform& t, const Levels& levels, size_t stop) {
	const size_t m = levels.m;
	const Words s = levels.work().first(2 * m);
	short_build<32>(levels, s);
	if (stop == 16) return;
	short_build<16>(levels, s);
	if (stop == 8) return;
	short_build<8>(levels, s);
	if (stop == 4) return;
	short_build<4>(levels, s);
	if (stop == 2) return;
	const Words data = s.first(m);
	const auto* roots = levels.tables.inverse_roots;
	small_stage<2, true>(data, 0, roots);
	small_stage<4, true>(data, 0, roots);
	y_transform<true>(data, 8, roots);
	const Factor inv(kInverseScales[0][levels.lg + 2]);
	for (size_t i = 0; i < m; i += 16)
		store(s.data() + i / 2, reduce(times(even_lanes(load(data.data() + i), load(data.data() + i + 8)), inv), kP));
	s[m / 2] = s[0], s[0] = 0;
	std::fill(s.begin() + m / 2 + 1, s.begin() + m, 0);
	t.forward(s.first(m));
}

template <int length>
inline void short_reverse(const Levels& levels, ConstWords src, Words out) {
	static_assert(length >= 4 && length <= 32 && std::has_single_bit(unsigned(length)));
	const size_t m = levels.m;
	const Words q = levels.short_level(length);
	for (size_t i = 0; i < 2 * m; i += 8 * length) {
		Vec a[length], p[length / 2], b[length];
		a[0] = broadcast(1);
		for (int k = 1; k < length; ++k) a[k] = load(q.data() + (i - i / length) + 8 * (k - 1));
		if constexpr (length >= 8) gather(src.data() + i / 2, p);
		else {
			const Vec x = load(src.data() + i / 2), y = load(src.data() + i / 2 + 8);
			p[0] = even_lanes(x, y);
			p[1] = even_lanes(_mm256_srli_epi64(x, 32), _mm256_srli_epi64(y, 32));
		}
		for (auto& x : p) x = canonical(x);
#pragma GCC unroll 32
		for (int k = 0; k < length; ++k) {
			Vec e = _mm256_setzero_si256(), o = e;
			for (int l = 0; l <= k / 2; ++l) {
				const Vec x = p[l], y = a[k - 2 * l];
				e = plus(e, product(x, y)), o = plus(o, product(_mm256_srli_epi64(x, 32), _mm256_srli_epi64(y, 32)));
			}
			b[k] = low(dot_product(e, o, k / 2 + 1));
		}
		scatter(out.data() + i, b);
	}
	short_shift<length, true>(out.subspan(m), levels.tables);
	for (size_t i = 0; i < m; i += 8) store(out.data() + i, low(add(load(out.data() + i), low(load(out.data() + m + i)))));
}

template <size_t length>
inline void short_quotient(Words q, ConstWords f) {
	constexpr Word c = blocked_ntt::detail::power(kR / 2, kP - std::countr_zero(length));
	const Factor scale(c), negative(kP - kR);
	for (size_t i = 0; i < f.size(); i += 8) {
		Vec a[length], b[length];
		gather(q.data() + length * i, a);
		b[0] = reduce(times(load(f.data() + i), scale), kP);
		for (size_t k = 1; k < length; ++k) {
			Vec even = _mm256_setzero_si256(), odd = even;
			for (size_t j = 1; j <= k; ++j) {
				const Vec x = a[j], y = b[k - j];
				even = plus(even, product(x, y));
				odd = plus(odd, product(_mm256_srli_epi64(x, 32), _mm256_srli_epi64(y, 32)));
			}
			b[k] = reduce(times(dot_product(even, odd, k), negative), kP);
		}
		scatter(q.data() + length * i, b);
	}
}

inline void reverse_tail(const Levels& levels, Words p, ConstWords pq, size_t stop) {
	const size_t m = levels.m;
	const Words s = levels.work().first(2 * m), work = levels.work().subspan(m, 2 * m);
	const Words lo = s.first(m), data = stop == 1 ? lo : p;
	const auto* roots = levels.tables.roots;
	const auto put = [&](size_t i, Vec x, Vec y) __attribute__((target("avx2"))) {
		const Vec a = _mm256_unpacklo_epi32(x, y), b = _mm256_unpackhi_epi32(x, y);
		store(lo.data() + 2 * i, _mm256_permute2x128_si256(a, b, 0x20));
		store(lo.data() + 2 * i + 8, _mm256_permute2x128_si256(a, b, 0x31));
	};
	if (stop == 1)
		for (size_t i = m / 2; i < m; i += 8) put(i - m / 2, load(p.data() + i), load(pq.data() + i));
	y_transform<false>(data, 8, roots);
	small_stage<4, false>(data, 0, roots);
	small_stage<2, false>(data, 0, roots);
	if (stop > 1) small_stage<1, false>(p, 0, roots);
	if (stop == 2) {
		for (size_t i = 0; i < m / 2; i += 8) {
			const Vec x = load(p.data() + i), d = even_lanes(load(lo.data() + 2 * i), load(lo.data() + 2 * i + 8));
			put(i, x, times(montgomery(x, d), Factor(kR)));
		}
	}
	if (stop <= 2) short_reverse<4>(levels, lo, work);
	else {
		if (stop == 4) short_quotient<4>(lo, p);
		else if (stop == 8) short_quotient<8>(lo, p);
		else short_quotient<16>(lo, p);
		if (stop != 8) std::copy_n(lo.data(), m, work.data());
	}
	if (stop < 8) short_reverse<8>(levels, work.first(m), s);
	if (stop < 16) short_reverse<16>(levels, s.first(m), work);
	short_reverse<32>(levels, work.first(m), s);
}

template <bool negative>
[[gnu::always_inline]] inline void row_graeffe(Vec* q, const Factor& s, Vec (&v)[4]) {
	Vec c[8], tc[8]{};
#pragma GCC unroll 8
	for (int i = 0; i < 8; ++i) {
		c[i] = canonical(q[i]);
		q[i] = i % 2 ? _mm256_sub_epi32(broadcast(kP), c[i]) : c[i];
		if (i >= 4) {
			const Vec x = reduce(times(c[i], s), kP);
			tc[i] = negative ? _mm256_sub_epi32(broadcast(kP), x) : x;
		}
	}
	graeffe_leaf(c, tc, v);
}

template <bool reverse>
[[gnu::noinline, gnu::flatten]] inline void row_products(const Tables& t, size_t k, const Vec* p, Vec* q, Vec* out) {
	const Factor s = entry(t.roots, k);
	if constexpr (reverse) {
		CompositionBottom::pair(p, s, q, 1, out, out + 8);
	} else {
		Vec a[4], b[4];
		row_graeffe<false>(q, s, a);
		row_graeffe<true>(q + 8, s, b);
		const Factor inv = entry(t.inverse_roots, k);
#pragma GCC unroll 4
		for (int i = 0; i < 4; ++i) out[i] = low(add(a[i], b[i])), out[i + 4] = times(diff(a[i], b[i]), inv);
	}
}

template <bool reverse>
inline void eight_rows(const Tables& t, const Word* src, Word* dst, size_t length, Word* saved, Word* scratch, bool packed, bool keep) {
	const size_t a = reverse ? length : 2 * length, b = reverse ? 2 * length : length;
	Word *f = reverse ? scratch : saved, *r = reverse ? scratch + 8 * length : scratch;
	if (!packed) transpose_rows<false>(src, f, a / 2);
	x_forward<false, 8>(t, ConstWords(packed ? src : f, 4 * a), Words(f, 8 * a), nullptr);
	for (size_t j = 0; j < length / 8; ++j) {
		row_products<reverse>(t, j, reinterpret_cast<Vec*>(f) + 8 * j, reinterpret_cast<Vec*>(saved) + 16 * j,
							  reinterpret_cast<Vec*>(r) + (reverse ? 16 : 8) * j);
	}
	x_inverse<true, 8>(t, Words(r, 8 * b), Words(keep ? dst : r, 4 * b), {});
	if (!keep) transpose_rows<true>(r, dst, b / 2);
}

inline void build_middle(Levels& levels) {
	const size_t m = levels.m;
	const Tables& t = levels.tables;
	const Words s = levels.work().first(2 * m), tmp = levels.row_scratch();
	const Words lo = s.first(m), hi = s.subspan(m);
	y_transform<false>(lo, m / 4, t.roots);
	for (size_t i = 0; i < m; i += 8) store(lo.data() + i, low(load(lo.data() + i)));
	for (int j = 2; j <= levels.lg - 6; ++j) {
		const size_t length = m >> j;
		const Words saved = levels.middle(j);
		const bool compact = saved.size() == m, packed = !compact && j > 3 && length < 4096;
		if (compact) std::copy_n(lo.data(), m, saved.data());
		if (packed) {
			for (size_t i = 0; i < m; i += 8 * length) transpose_rows<true>(lo.data() + i, hi.data() + i, length);
		} else std::copy_n(lo.data(), m, hi.data());
		shift_y<false>(hi, length, t);
		if (!compact && j >= 3 && length <= 4096) {
			for (size_t i = 0; i < 2 * m; i += 8 * length)
				eight_rows<false>(t, s.data() + i, lo.data() + i / 2, length, saved.data() + 2 * i, tmp.data(), packed && i < m, length > 64);
			continue;
		}
		for (size_t i = 0; i < 2 * m; i += length) {
			const Words q = compact ? tmp.subspan(m / 4, 2 * length) : saved.subspan(2 * i, 2 * length);
			x_forward<true>(t, s.subspan(i, length), q, tmp.data());
			x_inverse<true>(t, tmp.first(length), lo.subspan(i / 2, length / 2), {});
		}
	}
	y_scale(lo, levels.middle_scale());
}

inline Words reverse_middle(const Levels& levels) {
	const size_t m = levels.m;
	const Tables& t = levels.tables;
	const Words scratch = levels.row_scratch(), p = scratch.first(m / 4), tmp = scratch.subspan(m / 4, m / 2);
	const Words lo = levels.work().first(m), s = levels.work().subspan(m, 2 * m), hi = s.subspan(m);
	for (int j = levels.lg - 6; j >= 2; --j) {
		const size_t length = m >> j;
		const Words saved = levels.middle(j);
		const bool compact = saved.size() == m, packed = !compact && j > 3 && length < 4096;
		if (!compact && j >= 3 && length <= 4096) {
			for (size_t i = 0; i < 2 * m; i += 8 * length)
				eight_rows<true>(t, lo.data() + i / 2, s.data() + i, length, saved.data() + 2 * i, scratch.data(), length > 64, packed && i < m);
		} else {
			for (size_t i = 0; i < 2 * m; i += length) {
				const Words q = compact ? scratch.subspan(m, 2 * length) : saved.subspan(2 * i, 2 * length);
				if (compact) {
					if (i == m) shift_y<false>(saved, length, t);
					x_forward<true>(t, saved.subspan(i < m ? i : i - m, length), q, nullptr);
				}
				const CompositionBottom op{&t, p.data(), q.data()};
				x_forward<false>(t, lo.subspan(i / 2, length / 2), p.first(length), nullptr);
				x_inverse<false>(t, tmp.first(2 * length), s.subspan(i, length), op);
			}
		}
		shift_y<true>(hi, length, t);
		if (packed) {
			for (size_t i = 0; i < m; i += 8 * length) transpose_rows<false, true>(hi.data() + i, lo.data() + i, length, s.data() + i);
		} else for (size_t i = 0; i < m; i += 8) store(lo.data() + i, low(add(load(s.data() + i), low(load(hi.data() + i)))));
	}
	y_transform<true>(lo, m / 4, t.inverse_roots);
	const Word factor = blocked_ntt::detail::multiply_mod(kInverseScales[0][levels.lg + 2], blocked_ntt::detail::power(kR, 4));
	y_scale(lo, blocked_ntt::detail::multiply_mod(factor, levels.middle_scale()));
	return lo;
}

inline void build_levels(const Transform& t, ConstWords g, Levels& levels, size_t stop) {
	const size_t m = levels.m;
	const Words v = levels.first_scratch().first(m), q0 = levels.initial();
	q0[0] = 0;
	std::fill(q0.begin() + std::min(g.size(), m), q0.begin() + m, 0);
	std::copy(g.begin() + std::ptrdiff_t(std::min<size_t>(g.size(), 1)), g.begin() + std::ptrdiff_t(std::min(g.size(), m)),
			  q0.begin() + 1);
	const Tables& tables = levels.tables;
	forward_with(q0, m, tables, LevelBottom<true>{&tables, v.data()});
	inverse_with(v, tables, InverseBottom{tables.inverse_roots, v.data()}, graeffe_scale(levels.lg), Half::kLower);
	first_level(t, g, levels);
	build_middle(levels);
	build_tail(t, levels, stop);
}

}

inline int compose_log(size_t n) {
	if (n <= detail::kComposeBase) return Transform::kMinLog;
	return std::countr_zero(detail::compose_length(n)) + 1;
}

inline size_t compose_scratch(size_t n) {
	if (n <= detail::kComposeBase) return 0;
	return detail::Levels::scratch(detail::compose_length(n));
}

template <class Coefficient>
void compose_imported(const Transform& t, std::span<const Coefficient> f, ConstWords g, Words h, detail::Levels& levels) {
	static_assert(std::is_same_v<Coefficient, Word> || std::is_same_v<Coefficient, mint>);
	const size_t n = h.size();
	using blocked_poly::mint_scalar;
	size_t v = 1;
	while (v < g.size() && g[v] == 0) ++v;
	if (f.size() <= 1 || v >= g.size()) {
		std::fill(h.begin(), h.end(), 0u);
		if (n && !f.empty()) h[0] = mint_scalar(f[0]);
		return;
	}
	const size_t degree = (n - 1) / v;
	const size_t limit = degree >= f.size() || n < 512 ? 8 : n < 32768 ? 16 : 24;
	if (size_t k = std::min(f.size() - 1, degree); k <= limit) {
		const Words a = k == 1 ? h : levels.work().first(n);
		const size_t last = n - (k - 1) * v, hi = std::min(last, g.size());
		std::fill_n(a.data(), v, 0u);
		const Word scale = mint_scalar(f[k]);
		for (size_t i = v; i < hi; ++i) a[i] = blocked_ntt::detail::multiply_mod(g[i], scale);
		std::fill(a.data() + hi, a.data() + last, 0u);
		size_t built = 0;
		while (--k) {
			const size_t count = n - k * v, len = std::max<size_t>(64, 2 * std::bit_ceil(count));
			const Words x = levels.initial().first(len), y = levels.first().first(len);
			if (built != len) {
				t.forward(g.subspan(v, std::min(g.size() - v, len / 2)), 0, x);
				built = len;
			}
			a[0] = mint_scalar(f[k]);
			t.cyclic_product(a.first(count), 0, y, x, Half::kLower);
			std::copy_n(y.data(), count, a.data() + v);
		}
		a[0] = mint_scalar(f[0]);
		if (a.data() != h.data()) std::copy_n(a.data(), n, h.data());
		return;
	}
	const size_t stop = std::min<size_t>(16, std::bit_floor(v));
	detail::build_levels(t, g, levels, stop);
	const size_t m = levels.m;

	const Words last = levels.work();
	const Words p = last.subspan(Arena::footprint(m), m / stop), pq = last.subspan(2 * Arena::footprint(m), m);
	{
		const size_t size = std::min(f.size(), p.size());
		std::fill(p.begin(), p.end() - std::ptrdiff_t(size), 0);
		Word* const to = p.data() + (p.size() - size);
		const detail::Vec reverse = _mm256_setr_epi32(7, 6, 5, 4, 3, 2, 1, 0);
		size_t j = 0;
		for (; j + 8 <= size; j += 8) {
			static_assert(sizeof(Coefficient) == sizeof(Word));
			detail::Vec x;
			std::memcpy(&x, f.data() + size - 8 - j, sizeof(x));
			if constexpr (std::is_same_v<Coefficient, mint>) x = detail::reduce(x, detail::kP);
			_mm256_storeu_si256(reinterpret_cast<detail::Vec*>(to + j), _mm256_permutevar8x32_epi32(x, reverse));
		}
		for (; j < size; ++j) to[j] = mint_scalar(f[size - 1 - j]);
	}
	if (stop == 1) t.cyclic_product(p, 0, pq, last.first(m), Half::kUpper);

	detail::reverse_tail(levels, p, pq, stop);
	Words in = detail::reverse_middle(levels);
	detail::first_level_transposed(t, levels, in, levels.last_scratch());
	in = levels.last_scratch();
	const Words out = levels.first();

	const Words p0 = in.subspan(2 * m, m), r = out.first(2 * m);
	t.forward(p0.first(m / 2), 0, p0);
	detail::inverse_with(r, levels.tables, detail::CompositionBottom{&levels.tables, p0.data(), levels.initial().data()},
						 detail::kInverseScales[1][levels.lg + 1], Half::kLower);
	size_t k = 0;
	for (; k + 16 <= n; k += 16) {
		detail::Vec a[2];
		detail::spread(detail::load(in.data() + 3 * m + k / 2), a);
		for (size_t t = 0; t < 2; ++t)
			_mm256_storeu_si256(reinterpret_cast<detail::Vec*>(h.data() + k + 8 * t),
								detail::difference(a[t], detail::load(r.data() + k + 8 * t)));
	}
	for (; k < n; ++k) {
		const Word a = k % 2 ? 0 : in[3 * m + k / 2];
		h[k] = a >= r[k] ? a - r[k] : a + kModulus - r[k];
	}
}

inline void compose(const Transform& t, ConstWords f, ConstWords g, Words h, Words scratch) {
	if (h.size() <= detail::kComposeBase) return detail::compose_direct(f, g, h);
	detail::Levels levels(detail::compose_length(h.size()), scratch);
	compose_imported(t, f.first(std::min(f.size(), h.size())), g.first(std::min(g.size(), h.size())), h, levels);
}

class ComposeWorkspace {
	Arena arena_;
	Transform transform_;
	detail::Levels levels_;
	size_t n_;

	static size_t words(size_t m) {
		const size_t count = Transform::words(std::countr_zero(m) + 2) + Arena::footprint(detail::Levels::shared_words(m));
#if defined(MADV_HUGEPAGE)
		constexpr size_t page = (1 << 21) / sizeof(Word);
		if (count > page / 2 && count < page) return page;
#endif
		return count;
	}

	ComposeWorkspace(size_t n, size_t m)
		: arena_(words(m)), transform_(arena_, std::countr_zero(m) + 2),
		  levels_(m, arena_.take(detail::Levels::shared_words(m)), &transform_), n_(n) {}

public:
	explicit ComposeWorkspace(size_t n) : ComposeWorkspace(n, detail::compose_length(n)) {}

	Words outer() const { return levels_.work().subspan(2 * Arena::footprint(levels_.m), n_); }
	Words inner() const { return levels_.last_scratch().first(n_); }

	template <class Coefficient>
	void run(std::span<const Coefficient> f, size_t ng) {
		compose_imported(transform_, f, inner().first(ng), inner(), levels_);
	}
};

inline void native_compose(const mint* f, size_t nf, const mint* g, size_t ng, std::vector<mint>& out, size_t n) {
	nf = std::min(nf, n);
	ng = std::min(ng, n);
	ComposeWorkspace work(n);
	auto c = work.inner();
	for (size_t i = 0; i < ng; ++i) c[i] = coefficient_value(g[i]);
	work.run(std::span<const mint>(f, nf), ng);
	append_fps_words<true>(out, c.data(), c.size());
}

}
#pragma GCC pop_options
#endif
#endif
