#ifndef CP_COMPONENTS_FPS_COMPOSE_GENERIC_HPP
#define CP_COMPONENTS_FPS_COMPOSE_GENERIC_HPP

#include "fps_composition_stages.hpp"

namespace fps_detail::composition_fallback {
template<class F>
F compose(const F &f, const F &g, int deg = -1) {
	using T = typename F::value_type;
	if (deg < 0) deg = int(f.size());
	assert(0 <= deg && deg <= (1 << 22) && (g.empty() || g[0] == T(0)));
	const int count = std::min(deg, int(f.size()));
	if (count <= 1 || deg <= 32) {
		F r(deg);
		if (!count) return r;
		r[0] = f[count - 1];
		for (int i = count - 1; i-- > 0;) {
			for (int k = deg - i; k-- > 1;) {
				T a = 0, b = 0;
				const int m = std::min(k, int(g.size()) - 1);
				int j = 1;
				for (; j < m; j += 2) {
					a = a + g[j] * r[k - j];
					b = b + g[j + 1] * r[k - j - 1];
				}
				if (j == m) a = a + g[j] * r[k - j];
				r[k] = a + b;
			}
			r[0] = f[i];
		}
		return r;
	}
	auto stages = composition_stages(g, deg, count);
	F r(f.begin(), f.begin() + count);
	r.resize(stages.back().after);
	for (int level = int(stages.size()); level-- > 0;) {
		const auto &s = stages[level];
		const int n = s.width, next = (n + 1) / 2;
		F w(n * s.after);
		for (int y = 0; y < s.after; ++y)
			std::copy_n(r.begin() + y * next, next, w.begin() + y * n);
		trim(w);
		std::reverse(w.begin(), w.end());
		F even = multiply(w, s.even), odd = multiply(w, s.odd);
		auto get = [](const F &a, int i) { return std::size_t(i) < a.size() ? a[i] : T(0); };
		r.resize(n * s.before);
		for (int y = 0; y < s.before; ++y) for (int x = 0; x < n; ++x) {
			int i = int(w.size()) - 1 - y * n - x / 2;
			r[y * n + x] = (x & 1) == s.parity ? get(even, i) : -get(odd, i - (s.parity == 0));
		}
	}
	std::reverse(r.begin(), r.end());
	return r;
}
}

#endif
