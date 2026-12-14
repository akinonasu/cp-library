#ifndef CP_MATH_SINGLE_BERNOULLI_HPP
#define CP_MATH_SINGLE_BERNOULLI_HPP

#include "integer_power_table.hpp"
#include <cassert>

[[nodiscard]] inline mint single_bernoulli(int n) {
	assert(0 <= n && unsigned(n) < mint::mod() - 1);
	if (n == 0) return 1;
	if (n == 1) return mint::raw((mint::mod() - 1) / 2);
	if (n % 2) return 0;

	const int m = n / 2 + 1;
	const auto powers = integer_power_table(m, n);
	mint prefix = 0, weight = m, numerator = 0, denominator = 1;
	for (int i = 1; i <= m; ++i) {
		const mint factor = mint::raw(i) * mint::raw(m + i);
		numerator = numerator * factor + weight * (prefix + prefix + powers[i]);
		denominator *= factor;
		weight *= -mint::raw(i) * mint::raw(m - i);
		prefix += powers[i];
	}
	return numerator / denominator;
}

#endif
