#ifndef MIN_OF_MOD_OF_LINEAR_HPP
#define MIN_OF_MOD_OF_LINEAR_HPP

#include <algorithm>
#include <bit>
#include "../components/assert.hpp"
#include <cstdint>
#include <limits>
#include <numeric>

namespace min_mod_detail {
inline std::uint32_t binary_gcd(std::uint32_t x, std::uint32_t y) {
	const int shift = std::countr_zero(x | y);
	x >>= std::countr_zero(x);
	y >>= std::countr_zero(y);
	while (x != y) {
		const auto d = x - y;
		const auto smaller = std::min(x, y);
		y = (x < y ? 0u - d : d) >> std::countr_zero(d);
		x = smaller;
	}
	return x << shift;
}

template <class U>
inline U minimum(U n, U m, U a, U b) {
	U p = 1, q = 0;
	while (a) {
		const auto step = (m - b - 1) / a + 1;
		const auto jump = b >= a ? step * p + q : 0;
		if (n <= jump) break;
		n -= jump;
		b -= b >= a ? m - step * a : 0;
		q += m / a * p;
		const auto r = m % a;
		if (!r) break;
		const auto count = b / r;
		if (n <= count * q) return b - (n - 1) / q * r;
		n -= count * q;
		b %= r;
		p += a / r * q;
		a %= r;
		m = r;
	}
	return b;
}
}

inline std::uint64_t min_of_mod_of_linear(std::uint64_t n, std::uint64_t m, std::uint64_t a, std::uint64_t b) {
	assert(n > 0 && m > 0);
	if (a >= m) a %= m;
	if (b >= m) b %= m;
	if (!a || !b || n == 1) return b;
	if (n >= m) {
		if (m <= std::numeric_limits<std::uint32_t>::max())
			return std::uint32_t(b) % min_mod_detail::binary_gcd(std::uint32_t(a), std::uint32_t(m));
		return b % std::gcd(a, m);
	}
	if (m <= std::numeric_limits<std::uint32_t>::max())
		return min_mod_detail::minimum(std::uint32_t(n), std::uint32_t(m), std::uint32_t(a), std::uint32_t(b));
	return min_mod_detail::minimum(n, m, a, b);
}

#endif
