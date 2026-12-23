#ifndef CP_MATH_BELL_NUMBER_HPP
#define CP_MATH_BELL_NUMBER_HPP

#include "../fps/fps.hpp"
#include "../components/mint_factorials.hpp"
#include "../components/assert.hpp"
#include <vector>

namespace bell_number_detail {
inline constexpr int kDirectLimit = 128;

#if CP_GCC_LINUX64
inline bool use_native(int n) {
	return n >= kDirectLimit && mint_detail::Ops::vectorized();
}

#pragma GCC push_options
_Pragma("GCC target(\"avx2\")")
#pragma GCC optimize("O3")
using namespace fps_detail;
using namespace fps_detail::blocked_poly;
namespace d = fps_detail::blocked_poly::detail;
using Ops = mint_detail::Ops;

inline void transformed_product(const Transform &t, ConstWords a, ConstWords b, Words to) {
	using namespace d;
	const ProductBottom product{t.roots(), t.inverse_roots(), b.data()};
	transform_with(to, Source(a.data(), a.size(), 0), ForwardProductBottom<true, true>{product},
				   t.roots(), t.inverse_roots(), 0, Half::kBoth);
}

template<bool Last>
struct CoupledProduct {
	static constexpr bool kForward = false, kInverse = true;
	const Word *roots, *inverse_roots, *series;
	Word *inverse, *delta;
	size_t half;

	void operator()(Word *out, size_t count, size_t first) const {
		using namespace d;
		const InverseProductBottom product{{roots, inverse_roots, delta}, series};
		Window window[2][4];
		product.prepare(first, window[0]);
		for (size_t j = 0; j < count; ++j, out += 32) {
			const size_t block = first + j;
			if (j + 1 < count) product.prepare(block + 1, window[(j + 1) & 1]);
			Vec f[4];
#pragma GCC unroll 4
			for (int t = 0; t < 4; ++t) {
				const size_t i = 32 * block + 8 * t;
				const auto &a = window[j & 1][t];
				f[t] = leaf_product(a, delta + i);
				const Vec w = leaf_product(a, inverse + i);
				if constexpr (Last) {
					const Vec one = _mm256_setr_epi32(1, 0, 0, 0, 0, 0, 0, 0);
					const Vec x = reduce(w, kP);
					store(inverse + i, i < half ? difference(x, one) : difference(one, x));
				} else {
					store(delta + i, canonical(add(w, load(delta + i))));
				}
			}
			inverse_h1(f, Group(inverse_roots, block));
#pragma GCC unroll 4
			for (int t = 0; t < 4; ++t) store(out + 8 * t, f[t]);
		}
	}
};

inline void correction(ConstWords values, ConstWords q, const Ops::U *fact, Words out) {
	using namespace d;
	size_t i = 0;
	for (; i + 8 <= out.size(); i += 8) {
		const Vec x = _mm256_sub_epi32(add(load(values.data() + i), broadcast(kP)), load(q.data() + i));
		const Vec y = add(montgomery(x, Ops::load8(fact + i)), broadcast(1));
		store(out.data() + i, reduce(montgomery(y, load(out.data() + i)), kP));
	}
	for (; i < out.size(); ++i) {
		const Word x = values[i] + kP - q[i];
		out[i] = Ops::mul(Ops::mul(x, fact[i]) + 1, out[i]) % kP;
	}
}

[[gnu::noinline]] inline void finish(const Transform &t, Words q, Words g, const Ops::U *fact, Words h, Words gt,
				   Words ht, Words work) {
	using namespace d;
	const size_t m = q.size(), b = m / 2, count = g.size() - m;
	const size_t n = min(b, count), tail = count - n;
	const size_t k = max<size_t>(1u << (Transform::kMinLog - 1), std::bit_ceil(tail ? tail : n));
	const size_t r = tail ? b : k;
	const Words a = gt.first(m), block = gt.subspan(m), p = work.first(m), z = work.subspan(m);
	const Words first = g.subspan(b, b), second = g.subspan(m, n), last = g.subspan(m + n);

	t.forward(first, 0, z);
	const CoupledProduct<true> product{t.roots(), t.inverse_roots(), a.data(), ht.data(), z.data(), b};
	t.inverse_with(product, block);
	const auto shorten_inverse_error = [&]() __attribute__((target("avx2"))) {
		if (k == b) return;
		t.inverse(ht.first(b));
		t.forward(ht.first(k), 0, ht.first(2 * k));
	};
	if (!tail) shorten_inverse_error();
	t.cyclic_product(p.first(r), 0, h.first(2 * r), ht.first(2 * r), tail ? Half::kBoth : Half::kLower);
	for (size_t i = 0; i < r; i += 8) {
		const Vec v = difference(load(p.data() + b + i), load(h.data() + i));
		store(p.data() + b + i, v);
		store(p.data() + i, reduce(add(load(p.data() + i), v), kP));
	}
	correction(p, q, fact + m - 1, second);
	if (tail) {
		for (size_t i = 0; i < k; i += 8)
			store(p.data() + i, difference(load(p.data() + i), load(h.data() + b + i)));
		shorten_inverse_error();
		t.cyclic_product(p.subspan(b, k), 0, h.first(2 * k), ht.first(2 * k), Half::kLower);
		for (size_t i = 0; i < k; i += 8)
			store(p.data() + i, difference(load(p.data() + i), load(h.data() + i)));
		correction(p, q, fact + m + b - 1, last);
	}

	constexpr Word half = (kP + 1) / 2, third = (kP + 1) / 3, sixth = ntt::power(6, kP - 2);
	const auto transform_prefix = [&](size_t len) __attribute__((target("avx2"))) {
		t.forward(g.first(len), 0, a.first(2 * len));
		t.forward(first.first(len), 0, z.first(2 * len));
	};
	if (r < b) transform_prefix(r);
	for (size_t i = 0; i < r; i += 8)
		store(q.data() + i, reduce(times(load(block.data() + i), Factor(half)), kP));
	t.forward(q.first(r), 0, ht.first(2 * r));
	t.forward(second, 0, h.first(2 * r));
	const Transform::Pair products[] = {{a, h}, {ht, z}};
	t.inverse_product_sum(products, p.first(2 * r), tail ? Half::kBoth : Half::kLower);
	if (tail && k < b) {
		transform_prefix(k);
		t.forward(second.first(k), 0, h.first(2 * k));
		t.forward(q.first(k), 0, ht.first(2 * k));
	}
	std::copy_n(block.data(), b, first.data());
	for (size_t i = 0; i < n; i += 8) {
		const Vec x = reduce(add(load(block.data() + b + i), load(p.data() + i)), kP);
		store_first(second.data() + i, x, n - i);
	}
	if (!tail) return;
	for (size_t i = 0; i < 2 * k; i += 8)
		store(ht.data() + i, reduce(times(load(ht.data() + i), Factor(third + 1)), kP));
	for (size_t i = 0; i < k; i += 8) {
		const Vec x = load(second.data() + i);
		const Vec v = add(load(block.data() + b + i), add(x, x));
		store(q.data() + i, reduce(times(v, Factor(sixth)), kP));
	}
	t.forward(q.first(k), 0, q.first(2 * k));
	t.forward(last, 0, block.first(2 * k));
	const Transform::Pair terms[] = {{a, block}, {q, z}, {ht, h}};
	t.inverse_product_sum(terms, block.first(2 * k), Half::kLower);
	for (size_t i = 0; i < tail; i += 8) {
		const Vec x = reduce(add(load(block.data() + i), load(p.data() + b + i)), kP);
		store_first(last.data() + i, x, tail - i);
	}
}

inline size_t scratch_words(size_t n) {
	return Transform::words(exp_log(n)) + Arena::footprint(n) + exp_scratch(n);
}

template<bool Montgomery>
inline void compute(Arena &arena, Ops::U *fact, size_t n) {
	using namespace d;
	const size_t m = exp_length(n) / 2;
	const int lg = exp_log(n);
	static_assert(kDirectLimit == 2 * kExpBase);
	const Transform t(arena, lg);
	const Words g = arena.take(n), q = arena.take(m), h = arena.take(m);
	const Words gt = arena.take(2 * m), ht = arena.take(m), work = arena.take(2 * m);
	mint_detail::factorials(fact, g.data(), n);
	q[0] = 0;
	const Factor undo(ntt::power(kR, kP - 2));
	for (size_t i = 0; i < m / 2; i += 8)
		store_unaligned(q.data() + i + 1, reduce(times(load(g.data() + i), undo), kP));
	exp_direct(q, g.first(kExpBase));
	inverse_direct(g, h.first(kExpBase), 1);
	for (auto &x : (Montgomery ? g : h).first(kExpBase)) x = multiply_mod(x, kR);
	for (size_t s = kExpBase; s < m; s *= 2) {
		const Words a = gt.first(2 * s), b = ht.first(2 * s), delta = work.first(2 * s);
		t.forward(g.first(s), 0, a.first(s));
		transformed_product(t, q.first(s), a.first(s), delta.first(s));
		t.inverse(delta.first(s), a.subspan(s));
		t.forward(h.first(s), 0, b);
		t.forward_upper(a.subspan(s), 0, delta.subspan(s));
		const bool last = 2 * s == m;
		t.inverse_product(delta, b, delta, last ? Half::kBoth : Half::kLower);
		correction(delta.first(s), q, fact + s - 1, g.subspan(s, s));
		t.forward_upper(g.first(s), 0, a.subspan(s));
		if (last) break;
		const Word scale = kInverseScales[1][countr_zero(2 * s)];
		const Words tmp = gt.subspan(2 * s, 2 * s);
		t.forward(g.subspan(s, s), s, delta);
		const CoupledProduct<false> product{t.roots(), t.inverse_roots(), a.data(), b.data(), delta.data(), s};
		const Source empty(nullptr, 0, 0);
		product_to(t, tmp, empty, product, scale, Half::kUpper, g.subspan(s, s));
		const InverseProductBottom inverse{{t.roots(), t.inverse_roots(), b.data()}, delta.data()};
		product_to(t, tmp, empty, inverse, kP - scale, Half::kUpper, h.subspan(s, s));
	}
	finish(t, q, g, fact, h, gt, ht, work);
	size_t i = 0;
	for (; i + 8 <= n; i += 8) {
		auto x = Ops::mul8(load(g.data() + i), Ops::load8(fact + i));
		if constexpr (!Montgomery) x = reduce(x, kP);
		Ops::store8(fact + i, x);
	}
	for (; i < n; ++i) {
		const auto x = Ops::mul(g[i], fact[i]);
		fact[i] = Montgomery ? x : x % kP;
	}
}

inline std::vector<mint> native(size_t n) {
	Arena arena(scratch_words(n));
	std::vector<mint> result;
	prepare_fps_output(result, n);
	result.resize(n);
	compute<true>(arena, reinterpret_cast<Ops::U *>(result.data()), n);
	return result;
}
#pragma GCC pop_options
#endif
}

[[nodiscard]] inline std::vector<mint> bell_number(int n) {
	assert(0 <= n && n < (1 << 22));
	if (n < bell_number_detail::kDirectLimit) {
		std::vector<mint> result(n + 1);
		mint row[bell_number_detail::kDirectLimit];
		result[0] = row[0] = 1;
		for (int i = 1; i <= n; ++i) {
			mint x = row[i - 1];
			result[i] = x;
			for (int j = 0; j < i; ++j) {
				const mint y = row[j];
				row[j] = x;
				x += y;
			}
			row[i] = x;
		}
		return result;
	}
#if CP_GCC_LINUX64
	if (bell_number_detail::use_native(n)) return bell_number_detail::native(n + 1);
#endif
	fps f(n + 1), fact(n + 1);
	mint_detail::factorials(fact.data(), f.data(), n + 1);
	f[0] = 0;
	auto result = f.exp();
	for (int i = 0; i <= n; ++i) result[i] *= fact[i];
	return result;
}

#endif
