#ifndef CP_LIBRARY_MODULAR_POWER64_HPP
#define CP_LIBRARY_MODULAR_POWER64_HPP

#include "barrett32.hpp"
#include "montgomery.hpp"
#include "assert.hpp"
#include <cstdint>

namespace modular_power_detail {
inline std::uint64_t power(std::uint64_t a, std::uint64_t e, std::uint64_t m) {
	assert(m > 0);
	if (m <= UINT32_MAX) return Barrett32(std::uint32_t(m)).pow(std::uint32_t(a % m), e);
	if (m & 1) {
		Montgomery64 mod(m);
		return mod.reduce(mod.pow(mod.in(a), e));
	}
	std::uint64_t r = 1;
	for (; e; e >>= 1, a = __uint128_t(a) * a % m)
		if (e & 1) r = __uint128_t(r) * a % m;
	return r;
}
}

#endif
