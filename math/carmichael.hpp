#ifndef CP_LIBRARY_CARMICHAEL_HPP
#define CP_LIBRARY_CARMICHAEL_HPP

#include "factorize.hpp"
#include <array>
#include <bit>
#include "../components/assert.hpp"
#include <cstdint>
#include <numeric>

inline std::uint64_t carmichael(std::uint64_t n) {
	assert(n > 0);
	const int e = std::countr_zero(n);
	std::uint64_t result = e < 2 ? 1 : std::uint64_t(1) << (e == 2 ? 1 : e - 2);
	n >>= e;
	if (n == 1) return result;
	if (n <= UINT32_MAX) {
		if (n >= (1u << 26) && is_prime(n)) return std::lcm(result, n - 1);
		struct Trial { std::uint32_t p, inverse, bound; };
		static constexpr auto trials = [] {
			std::array<Trial, 96> table{};
			int used = 0;
			for (std::uint32_t p = 3; p < 512; p += 2) {
				bool prime = true;
				for (std::uint32_t d = 3; d * d <= p; d += 2) if (p % d == 0) prime = false;
				if (!prime) continue;
				std::uint32_t r = p;
				for (int i = 0; i < 4; ++i) r *= 2 - p * r;
				table[used++] = {p, r, UINT32_MAX / p};
			}
			return table;
		}();
		auto x = std::uint32_t(n);
		for (const auto& t : trials) {
			if (x < t.p * t.p) return std::lcm(result, x == 1 ? 1 : x - 1);
			auto q = x * t.inverse;
			if (q > t.bound) continue;
			auto term = t.p - 1;
			x = q;
			while ((q = x * t.inverse) <= t.bound) x = q, term *= t.p;
			result = std::lcm(result, term);
		}
		if (x < 512 * 512) return std::lcm(result, x == 1 ? 1 : x - 1);
		n = x;
	}
	auto primes = factorize(n);
	for (std::size_t i = 0; i < primes.size();) {
		const auto p = primes[i++];
		auto term = p - 1;
		while (i < primes.size() && primes[i] == p) term *= p, ++i;
		result = std::lcm(result, term);
	}
	return result;
}

#endif
