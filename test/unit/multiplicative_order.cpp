#include "math/multiplicative_order.hpp"
#include <cassert>
#include <cstdint>
#include <numeric>

int main() {
	using U = std::uint64_t;
	for (U m = 1; m <= 200; ++m) {
		U exponent = 1;
		for (U a = 0; a <= 2 * m; ++a) {
			const auto actual = multiplicative_order(a, m);
			if (std::gcd(a, m) != 1) {
				assert(!actual);
				continue;
			}
			U n = 1, v = a % m;
			while (v != 1 % m) v = v * a % m, ++n;
			assert(actual == n);
			exponent = std::lcm(exponent, n);
		}
		assert(carmichael(m) == exponent);
	}
	for (U p = 3; p <= 541; p += 2) {
		bool is_prime = true;
		for (U d = 2; d * d <= p; ++d) if (p % d == 0) is_prime = false;
		if (!is_prime) continue;
		for (U x = p; x <= UINT32_MAX; x *= p) assert(carmichael(x) == (x / p) * (p - 1));
	}
	assert(carmichael(UINT32_MAX) == 65536);
	assert(carmichael(4294967291ULL) == 4294967290ULL);
	constexpr U prime = 18446744073709551557ULL;
	assert(carmichael(prime) == prime - 1);
	assert(carmichael(UINT64_MAX) == 17153064960ULL);
	assert(carmichael(U(1) << 63) == U(1) << 61);
	assert(multiplicative_order(5, U(1) << 63) == U(1) << 61);
	assert(multiplicative_order(2, prime) == prime - 1);
	assert(multiplicative_order(2, UINT64_MAX) == 64);
	assert(multiplicative_order(UINT64_MAX - 1, UINT64_MAX) == 2);
}
