#ifndef CP_MATH_BELL_NUMBER_HPP
#define CP_MATH_BELL_NUMBER_HPP

#include "../fps/fps.hpp"
#include "../components/mint_factorials.hpp"
#include <cassert>
#include <vector>

#if CP_GCC_LINUX64
#pragma GCC push_options
_Pragma("GCC target(\"avx2\")")
#pragma GCC optimize("O3")
namespace bell_number_detail {
using namespace fps_detail;
using namespace fps_detail::blocked_poly;
namespace d = fps_detail::blocked_poly::detail;
using Ops = mint_detail::Ops;

struct CoupledProduct {
	static constexpr bool kForward = false, kInverse = true;
	const Word *roots, *inverse_roots, *series, *inverse;
	Word *delta;

	void operator()(Word *out, size_t count, size_t first) const {
		using namespace d;
		const InverseProductBottom product{{roots, inverse_roots, delta}, series};
		const Factor scale(kR);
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
				const Vec w = times(leaf_product(a, inverse + i), scale);
				store(delta + i, canonical(add(w, load(delta + i))));
			}
			inverse_h1(f, Group(inverse_roots, block));
#pragma GCC unroll 4
			for (int t = 0; t < 4; ++t) store(out + 8 * t, f[t]);
		}
	}
};

inline void correction(ConstWords values, ConstWords q, const Ops::U *fact, ConstWords invfact, Words out) {
	using namespace d;
	size_t i = 0;
	for (; i + 8 <= out.size(); i += 8) {
		const Vec x = difference(load(values.data() + i), load(q.data() + i));
		const Vec y = add(montgomery(x, Ops::load8(fact + i)), broadcast(1));
		store(out.data() + i, reduce(montgomery(y, load(invfact.data() + i)), kP));
	}
	for (; i < out.size(); ++i) {
		const Word x = values[i] + kP - q[i];
		out[i] = Ops::mul(Ops::mul(x, fact[i]) + 1, invfact[i]) % kP;
	}
}

inline void finish(const Transform &t, Words q, Words g, const Ops::U *fact, Words h, Words gt,
				   ConstWords ht, Words work) {
	using namespace d;
	const size_t m = q.size(), b = m / 2, count = g.size() - m;
	const Words base = gt.first(m), full = gt.subspan(m), r = work.first(m), v = work.subspan(m);
	t.forward(g.first(m), 0, full);
	if (count > b + b / 2) {
		const Words first = g.subspan(m, b), second = g.subspan(m + b);
		t.forward_product(q, 0, v, full);
		t.inverse(v, h, Half::kLower);
		t.cyclic_product(h.first(b), 0, h, ht, Half::kLower);
		correction(h, q, fact + m - 1, first, first);
		for (size_t i = 0; i < b; i += 8) store(h.data() + i, difference(broadcast(0), load(h.data() + i)));
		t.forward(h.first(b), 0, h);
		const Transform::Pair quotient[] = {{v, ht}, {h, r}};
		t.inverse_product_sum(quotient, h, Half::kUpper);
		correction(h.subspan(b), q.subspan(b), fact + m + b - 1, second, second);
		t.forward(first, 0, v);
		t.forward(second, b, h);
		const Transform::Pair terms[] = {{v, full}, {h, base}};
		t.inverse_product_sum(terms, q, Half::kUpper);
		std::copy_n(q.data() + b, second.size(), second.data());
		t.inverse_product(v, base, h, Half::kLower);
		std::copy_n(h.data(), b, first.data());
		return;
	}

	const size_t tail = count <= b ? count : count - b;
	const size_t k = max<size_t>(1u << (Transform::kMinLog - 1), std::bit_ceil(tail));
	t.cyclic_product(q, 0, r, full, count <= b ? Half::kLower : Half::kBoth);
	if (count <= b) {
		if (k < b) {
			t.forward(h.first(k), 0, full.first(2 * k));
			ht = full.first(2 * k);
			t.forward(g.first(k), 0, base.first(2 * k));
		}
		t.cyclic_product(r.first(k), 0, v.first(2 * k), ht, Half::kLower);
		correction(v, q, fact + m - 1, g.subspan(m), r.first(count));
		product_to(t, v.first(2 * k), Source(r.data(), count, 0), ProductBottom{t.roots(), t.inverse_roots(), base.data()},
				   kInverseScales[1][countr_zero(2 * k)], Half::kLower, g.subspan(m));
		return;
	}

	t.cyclic_product(r.first(b), 0, v, ht, Half::kLower);
	t.forward(h.first(k), 0, v.subspan(b, 2 * k));
	t.cyclic_product(v.first(b), 0, h, full, Half::kUpper);
	for (size_t i = b; i < b + k; i += 8)
		store(h.data() + i, difference(load(r.data() + i), load(h.data() + i)));
	t.cyclic_product(h.subspan(b, k), 0, h.first(2 * k), v.subspan(b, 2 * k), Half::kLower);
	std::copy_n(h.data(), k, v.data() + b);
	correction(v, q, fact + m - 1, g.subspan(m), r.first(count));
	t.cyclic_product(r.first(b), 0, v, base);
	const Words a = h.first(2 * k), c = q.first(2 * k), x = base.first(2 * k), y = full.first(2 * k);
	t.forward(r.first(k), 0, a);
	t.forward(g.subspan(b, k), 0, c);
	t.forward(r.subspan(b, tail), 0, x);
	t.forward(g.first(k), 0, y);
	const Transform::Pair terms[] = {{a, c}, {x, y}};
	t.inverse_product_sum(terms, r.first(2 * k), Half::kLower);
	for (size_t i = 0; i < tail; i += 8)
		store_first(g.data() + m + b + i, reduce(add(load(v.data() + b + i), load(r.data() + i)), kP), tail - i);
	std::copy_n(v.data(), b, g.data() + m);
}

inline std::vector<mint> native(size_t n) {
	using namespace d;
	const size_t m = exp_length(n) / 2;
	const int lg = exp_log(n);
	Arena arena(Transform::words(lg) + Arena::footprint(n) + exp_scratch(n));
	const Transform t(arena, lg);
	const Words g = arena.take(n), q = arena.take(m), h = arena.take(m);
	const Words gt = arena.take(2 * m), ht = arena.take(m), work = arena.take(2 * m);
	std::vector<mint> result;
	prepare_fps_output(result, n);
	result.resize(n);
	auto fact = reinterpret_cast<Ops::U *>(result.data());
	mint_detail::factorials(fact, g.data(), n);
	q[0] = 0;
	const Factor undo(ntt::power(kR, kP - 2));
	for (size_t i = 0; i < m; i += 8)
		store_first(q.data() + i + 1, reduce(times(load(g.data() + i), undo), kP), m - i - 1);
	exp_direct(q, g.first(kExpBase));
	for (auto &x : g.first(kExpBase)) x = multiply_mod(x, kR);
	inverse_direct(g, h.first(kExpBase));
	for (size_t s = kExpBase; s < m; s *= 2) {
		const Words a = gt.first(2 * s), b = ht.first(2 * s), delta = work.first(2 * s);
		t.forward(g.first(s), 0, a.first(s));
		t.forward_product(q.first(s), 0, delta.first(s), a.first(s));
		t.inverse(delta.first(s), a.subspan(s));
		t.forward(h.first(s), 0, b);
		t.forward_upper(a.subspan(s), 0, delta.subspan(s));
		t.inverse_product(delta, b, delta, Half::kLower);
		correction(delta.first(s), q, fact + s - 1, g.subspan(s, s), delta.subspan(s));
		t.forward_upper(g.first(s), 0, a.subspan(s));
		const Word scale = kInverseScales[1][countr_zero(2 * s)];
		if (2 * s == m && n - m <= s + s / 2) {
			const ProductBottom product{t.roots(), t.inverse_roots(), a.data()};
			product_to(t, delta, Source(delta.data() + s, s, s), product, scale, Half::kUpper, g.subspan(s, s));
			break;
		}
		const Words tmp = gt.subspan(2 * s, 2 * s);
		t.forward(delta.subspan(s), s, delta);
		const CoupledProduct product{t.roots(), t.inverse_roots(), a.data(), b.data(), delta.data()};
		const Source empty(nullptr, 0, 0);
		product_to(t, tmp, empty, product, scale, Half::kUpper, g.subspan(s, s));
		if (2 * s == m) break;
		const InverseProductBottom inverse{{t.roots(), t.inverse_roots(), b.data()}, delta.data()};
		product_to(t, tmp, empty, inverse, kP - scale, Half::kUpper, h.subspan(s, s));
	}
	finish(t, q, g, fact, h, gt, ht, work);
	size_t i = 0;
	for (; i + 8 <= n; i += 8) Ops::store8(fact + i, Ops::mul8(load(g.data() + i), Ops::load8(fact + i)));
	for (; i < n; ++i) fact[i] = Ops::mul(g[i], fact[i]);
	return result;
}
}
#pragma GCC pop_options
#endif

[[nodiscard]] inline std::vector<mint> bell_number(int n) {
	assert(0 <= n && n < (1 << 22));
#if CP_GCC_LINUX64
	if (n >= 256 && mint_detail::Ops::vectorized() && (n < 4096 || unsigned(n) - std::bit_floor(unsigned(n)) >= 16))
		return bell_number_detail::native(n + 1);
#endif
	fps f(n + 1), fact(n + 1);
	mint_detail::factorials(fact.data(), f.data(), n + 1);
	f[0] = 0;
	auto result = f.exp();
	for (int i = 0; i <= n; ++i) result[i] *= fact[i];
	return result;
}

#endif
