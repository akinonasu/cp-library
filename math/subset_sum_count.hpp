#ifndef CP_MATH_SUBSET_SUM_COUNT_HPP
#define CP_MATH_SUBSET_SUM_COUNT_HPP

#include "../fps/fps.hpp"
#include "../components/assert.hpp"
#include <vector>

[[nodiscard]] inline std::vector<mint> subset_sum_count(const std::vector<int> &a, int limit) {
	assert(0 <= limit && limit < (1 << 22));
	std::vector<mint> count(limit + 1);
	mint scale = 1;
	for (int x : a) {
		assert(x >= 0);
		if (!x) scale += scale;
		else if (x <= limit) count[x] += 1;
	}
	fps f(limit + 1);
	for (int i = 1; i <= limit; ++i) {
		if (count[i] == 0) continue;
		const mint term = i * count[i];
		for (int j = i; j <= limit; j += 2 * i) {
			f[j] += term;
			if (j + i <= limit) f[j + i] -= term;
		}
	}
	const auto &inv = fps_detail::Operations<mint>::inverses(limit);
	for (int i = 1; i <= limit; ++i) f[i] *= inv[i];
	auto result = f.exp();
	if (scale != 1) result *= scale;
	return result;
}

#endif
