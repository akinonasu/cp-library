#ifndef CP_LIBRARY_MULTIPLICATIVE_ORDER_HPP
#define CP_LIBRARY_MULTIPLICATIVE_ORDER_HPP

#include "carmichael.hpp"
#include "../components/modular_power64.hpp"
#include "../components/assert.hpp"
#include <cstdint>
#include <numeric>
#include <optional>

inline std::optional<std::uint64_t> multiplicative_order(std::uint64_t a, std::uint64_t m) {
	assert(m > 0);
	if (m == 1) return 1;
	a %= m;
	if (a == 1) return 1;
	if (std::gcd(a, m) != 1) return std::nullopt;
	auto order = carmichael(m);
	std::uint64_t skip = 0;
	for (auto p : factorize(order)) {
		if (p == skip) continue;
		if (modular_power_detail::power(a, order / p, m) == 1) order /= p;
		else skip = p;
	}
	return order;
}

#endif
