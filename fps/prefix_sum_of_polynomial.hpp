#ifndef CP_FPS_PREFIX_SUM_OF_POLYNOMIAL_HPP
#define CP_FPS_PREFIX_SUM_OF_POLYNOMIAL_HPP

#include "fps.hpp"
#include "../components/mint_factorials.hpp"
#include <algorithm>
#include "../components/assert.hpp"
#include <type_traits>
#include <vector>

template <class T>
[[nodiscard]] FormalPowerSeries<T> prefix_sum_of_polynomial(const std::vector<T> &f) {
	using O = fps_detail::Operations<T>;
	assert(f.size() <= (1u << 22));
	if constexpr (!std::is_same_v<T, mint>) {
		return O::export_work(prefix_sum_of_polynomial(O::import_work(f)));
	} else {
		const int n = int(f.size());
		if (!n) return {0};
		fps a(n + 1), inverse(n + 1);
		mint_detail::factorials(a.data(), inverse.data(), n + 1);
		a.resize(n);
		O::pointwise(a, a, f, n);
		std::reverse(a.begin(), a.end());
		fps denominator(inverse.begin() + 1, inverse.end());
		auto b = a.div_series(denominator);
		b.emplace_back(0);
		std::reverse(b.begin(), b.end());
		O::pointwise(b, b, inverse, n + 1);
		return b;
	}
}

#endif
