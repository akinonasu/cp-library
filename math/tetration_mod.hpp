#ifndef CP_LIBRARY_TETRATION_MOD_HPP
#define CP_LIBRARY_TETRATION_MOD_HPP

#include "carmichael.hpp"
#include "../components/modular_power64.hpp"
#include "../components/assert.hpp"
#include <cstdint>
#include <numeric>

namespace tetration_detail {
using U = std::uint64_t;

inline U capped(U a, U b, U limit) {
	U value = 1;
	while (b-- && value < limit) {
		U power = 1;
		for (U i = 0; i < value; ++i) {
			if (a >= limit) return limit;
			power *= a;
			if (power >= limit) return limit;
		}
		value = power;
	}
	return value;
}
}

inline std::uint64_t tetration_mod(std::uint64_t a, std::uint64_t b, std::uint64_t m) {
	assert(m > 0);
	if (m == 1) return 0;
	if (b == 0 || a == 1) return 1;
	if (a == 0) return !(b & 1);
	if (b == 1) return a % m;
	if (b == 2) return modular_power_detail::power(a, a, m);
	std::uint64_t coprime = m, threshold = 0;
	for (;;) {
		auto g = std::gcd(a, coprime);
		if (g == 1) break;
		coprime /= g;
		++threshold;
	}
	if (threshold) {
		const auto small = tetration_detail::capped(a, b - 1, threshold);
		if (small < threshold) return modular_power_detail::power(a, small, m);
		if (coprime == 1) return 0;
	}
	const auto period = carmichael(coprime);
	auto exponent = tetration_mod(a, b - 1, period);
	if (exponent < threshold) exponent += (1 + (threshold - exponent - 1) / period) * period;
	return modular_power_detail::power(a, exponent, m);
}

#endif
