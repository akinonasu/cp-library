#ifndef CP_FPS_POLYNOMIAL_ROOTS_HPP
#define CP_FPS_POLYNOMIAL_ROOTS_HPP

#include "polynomial_gcd.hpp"
#include "taylor_shift.hpp"
#include "../components/splitmix64.hpp"
#include <bit>
#include <chrono>

#if CP_GCC_X86
#pragma GCC push_options
#pragma GCC optimize("O3")
#endif

namespace fps_detail::roots {
using O = Operations<mint>;

inline void graeffe(fps &p, fps &b, int steps) {
	const int n = int(p.size()), size = std::bit_ceil(unsigned(n));
	for (int j = 0; j < steps; ++j) {
		p.resize(2 * size), b.resize(2 * size);
		O::ntt_half(p), O::ntt_half(b);
		NTT::reduce_pairs<false>(O::words(b), O::words(p), nullptr, size);
		p.resize(size), b.resize(size);
		O::ntt_inverse(p), O::ntt_inverse(b);
	}
	p.resize(n), b.resize(n - 1);
}

inline bool extract(const fps &f, mint shift, std::vector<mint> &roots) {
	const int d = int(f.size()) - 1;
	const int length = std::max(1u, std::bit_ceil(unsigned(d)) / 8);
	const int steps = 23 - std::countr_zero(unsigned(length));
	fps p = taylor_shift(f, shift), b = p.diff();
	if (p[0] == 0) roots.push_back(shift);
	graeffe(p, b, steps);
	fps weights(d + 1);
	for (int i = 1; i <= d; ++i) weights[i] = p[i] * i;
	fps values(length), derivative(length), tangent(length);
	const mint step = mint(3).pow(1 << 23);
	mint first = 1;
	bool complete = true;
	fps top, bottom;
	for (int j = 0; j < 119; ++j, first *= step) {
		const mint wrap = first.pow(length);
		auto evaluate = [&](const fps &g, fps &out) {
			std::fill(out.begin(), out.end(), mint(0));
			for (int i = int(g.size()) - 1; i >= 0; --i) {
				mint &x = out[i & (length - 1)];
				x = x * wrap + g[i];
			}
			O::geometric_scale(out, 1, first);
			O::ntt(out);
		};
		evaluate(p, values);
		if (std::find(values.begin(), values.end(), mint(0)) == values.end()) continue;
		evaluate(weights, derivative);
		evaluate(b, tangent);
		for (int i = 0; i < length; ++i) if (values[i] == 0) {
			if (tangent[i] == 0) complete = false;
			else {
				top.push_back(derivative[i]);
				bottom.push_back(tangent[i]);
			}
		}
	}
	fps inverse(bottom.size());
	O::batch_inverse(inverse, bottom);
	const mint factor = 1 << steps;
	for (std::size_t i = 0; i < top.size(); ++i) roots.push_back(shift + factor * top[i] * inverse[i]);
	return complete;
}

inline fps product(const mint *x, int n) {
	if (n == 1) return {-x[0], 1};
	return product(x, n / 2) * product(x + n / 2, n - n / 2);
}

inline std::vector<mint> find(fps f) {
	f.trim();
	assert(!f.empty() && f.size() <= (1u << 22));
	std::vector<mint> roots;
	if (f.size() > 3) {
		auto repeated = polynomial_gcd(f, f.diff());
		if (repeated.size() > 1) f = f.divmod(repeated).first;
	}
	SplitMix64 random(std::chrono::steady_clock::now().time_since_epoch().count());
	while (f.size() > 3) {
		const auto begin = roots.size();
		if (extract(f, mint::raw(random() % mint::mod()), roots)) return roots;
		if (roots.size() > begin)
			f = f.divmod(product(roots.data() + begin, int(roots.size() - begin))).first;
	}
	if (f.size() == 3) {
		const mint delta = f[1] * f[1] - 4 * f[0] * f[2], root = O::mod_sqrt(delta);
		if (root * root == delta) {
			const mint scale = (2 * f[2]).inv();
			roots.push_back((-f[1] + root) * scale);
			if (root != 0) roots.push_back((-f[1] - root) * scale);
		}
	} else if (f.size() == 2) roots.push_back(-f[0] / f[1]);
	return roots;
}
}

template<class T>
std::vector<T> polynomial_roots(FormalPowerSeries<T> f) {
	using O = fps_detail::Operations<T>;
	if constexpr (!std::is_same_v<T, mint>)
		return O::export_work(polynomial_roots(O::import_work(f)));
	else {
		auto roots = fps_detail::roots::find(std::move(f));
		std::sort(roots.begin(), roots.end(), [](T a, T b) { return a.val() < b.val(); });
		return roots;
	}
}

#if CP_GCC_X86
#pragma GCC pop_options
#endif

#endif
