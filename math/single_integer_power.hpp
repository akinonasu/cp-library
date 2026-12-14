#ifndef CP_MATH_SINGLE_INTEGER_POWER_HPP
#define CP_MATH_SINGLE_INTEGER_POWER_HPP

#include "mint.hpp"
#include <cassert>

[[nodiscard]] inline mint single_integer_power(long long n, long long k) {
	assert(k >= 0);
	return mint(n).pow(k);
}

#endif
