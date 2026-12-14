#ifndef CP_FPS_BERLEKAMP_MASSEY_MINT_HPP
#define CP_FPS_BERLEKAMP_MASSEY_MINT_HPP

#include "berlekamp_massey.hpp"
#include "../math/mint.hpp"
#include "../components/polynomial_gcd_blocked.hpp"

namespace berlekamp_massey_detail {
#if CP_GCC_LINUX64
#pragma GCC push_options
_Pragma("GCC target(\"avx2\")")
#pragma GCC optimize("O3")
inline std::vector<unsigned> half_recurrence(const std::vector<unsigned>& values) {
	using namespace fps_detail::blocked_poly;
	using gcd_detail::HalfGcd;
	using Poly = std::vector<unsigned>;
	const auto n = values.size(), k = n / 2, limit = n - k;
	Poly a(n + 1), b(values.rbegin(), values.rend());
	a[n] = 1;
	while (!b.empty() && !b.back()) b.pop_back();
	if (b.empty()) return {};
	Arena arena(HalfGcd::words(n));
	HalfGcd gcd(arena, n);
	auto m = gcd.matrix(k, 0);
	gcd.jump(a.data(), n, b.data(), std::ptrdiff_t(b.size()) - 1, k, m, 0xA);
	Poly v(m.entry[3], m.entry[3] + m.size[3]);
	const auto times = [](const Poly& x, const Poly& y) {
		return convolution_mod<unsigned, convolution_mod_detail::FullBackend>(x, y, 998244353);
	};
	if (v.size() <= limit) {
		Poly d = times(v, b);
		d.resize(limit);
		while (!d.empty() && !d.back()) d.pop_back();
		if (d.size() >= v.size()) {
			Poly u(m.entry[1], m.entry[1] + m.size[1]);
			if (m.progress) {
				a = times(u, b);
				a.resize(n + 1 - m.progress);
			}
			Poly q(quotient_size(a.size(), d.size())), r(d.size() - 1);
			Arena work(divide_words(a.size(), d.size()));
			divide(work, a, d, q, r);
			v = times(q, v);
			for (size_t i = 0; i < u.size(); ++i) v[i] = gcd_detail::mod_sub(v[i], u[i]);
		}
	}
	const unsigned factor = gcd_detail::mod_negate(gcd_detail::mod_inverse(v.back()));
	v.pop_back();
	std::reverse(v.begin(), v.end());
	for (auto& x : v) x = gcd_detail::mod_mul(x, factor);
	return v;
}
#pragma GCC pop_options
#endif
}

inline std::vector<mint> berlekamp_massey(const std::vector<mint> &sequence) {
#if CP_GCC_LINUX64
	if (sequence.size() >= 2048 && sequence.size() <= (1u << 14) && field_detail::avx2()) {
		using Ops = field_detail::ModularField<mint>;
		std::vector<std::uint32_t> values(sequence.size());
		for (std::size_t i = 0; i < sequence.size(); ++i) values[i] = sequence[i].val();
		auto coefficients = berlekamp_massey_detail::restore<Ops, true>(values, 64 * values.size());
		if (!coefficients) coefficients = berlekamp_massey_detail::half_recurrence(values);
		std::vector<mint> result;
		result.reserve(coefficients->size());
		for (auto x : *coefficients) result.push_back(mint::raw(x));
		return result;
	}
#endif
	return berlekamp_massey<mint>(sequence);
}

#endif
