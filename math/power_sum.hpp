#ifndef CP_MATH_POWER_SUM_HPP
#define CP_MATH_POWER_SUM_HPP

#include "sum_of_exponential_times_polynomial.hpp"
#include <cassert>

[[nodiscard]] inline mint power_sum(long long n, int k) {
	assert(n >= 0 && k >= 0 && unsigned(k) < mint::mod() - 1);
	if (!k) return mint(n);
	return sum_of_exponential_times_polynomial(1, k, n % mint::mod() + 1);
}

#endif
