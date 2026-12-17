#ifndef CP_FPS_COMPOSE_HPP
#define CP_FPS_COMPOSE_HPP

#include "fps.hpp"
#include "../components/fps_compose_blocked.hpp"
#include "../components/fps_compose_generic.hpp"
#include <numeric>

#if CP_GCC_X86
#pragma GCC push_options
#pragma GCC optimize("O3")
#endif

#ifndef CP_FPS_COMPOSE_API
#define CP_FPS_COMPOSE_API 1
template<class T>
FormalPowerSeries<T> compose(const FormalPowerSeries<T> &f, const FormalPowerSeries<T> &g, int deg = -1) {
	using F = FormalPowerSeries<T>;
	using O = fps_detail::Operations<T>;
	if (deg < 0) deg = int(f.size());
	assert(deg >= 0 && (g.empty() || g[0] == T(0)));
	if (!deg) return {};
	if constexpr (!std::is_same_v<T, mint>)
		return O::export_work(compose<mint>(O::import_work(f), O::import_work(g), deg));
	int m = std::min<int>(g.size(), deg), first = 1;
	while (m > 1 && g[m - 1] == T(0)) --m;
	while (first < m && g[first] == T(0)) ++first;
	int n = std::min<int>(f.size(), (deg - 1) / first + 1);
	while (n > 1 && f[n - 1] == T(0)) --n;
	if (n <= 1 || m <= 1) {
		F result(deg);
		if (n) result[0] = f[0];
		return result;
	}
	if (m == first + 1) {
		F result(deg);
		T power = 1;
		for (int i = 0; i < n; ++i) result[i * first] = f[i] * power, power *= g[first];
		return result;
	}
	if (first > 1) {
		int stride = first;
		for (int i = first + 1; i < m && stride > 1; ++i)
			if (g[i] != T(0)) stride = std::gcd(stride, i);
		if (stride > 1) {
			F inner((m - 1) / stride + 1);
			for (int i = 1; i < int(inner.size()); ++i) inner[i] = g[i * stride];
			auto h = compose(f, inner, (deg - 1) / stride + 1);
			F result(deg);
			for (int i = 0; i < int(h.size()); ++i) result[i * stride] = h[i];
			return result;
		}
	}
	if (deg <= 32) return fps_detail::composition_fallback::compose(f, g, deg);
	if (n <= 8) {
		F result, inner = g.pre(m);
		for (int i = n; i-- > 0;) {
			result = F::multiply(result, inner).pre(deg);
			result += f[i];
		}
		result.resize(deg);
		return result;
	}
#if CP_GCC_LINUX64
	if constexpr (std::is_same_v<T, mint>) {
		if (fps_detail::NTT::vectorized() && deg <= (1 << 22)) {
			F result;
			fps_detail::composition_poly::native_compose(f.data(), n, g.data(), m, result, deg);
			return result;
		}
	}
#endif
	return fps_detail::composition_fallback::compose(f.pre(n), g.pre(m), deg);
}

#endif

#if CP_GCC_X86
#pragma GCC pop_options
#endif

#endif
