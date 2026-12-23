#ifndef CP_MATH_INTEGER_POWER_TABLE_HPP
#define CP_MATH_INTEGER_POWER_TABLE_HPP

#include "mint.hpp"
#include "../components/assert.hpp"
#include <vector>

[[nodiscard]] inline std::vector<mint> integer_power_table(int n, int k) {
	assert(0 <= n && unsigned(n) < mint::mod() && k >= 0);
	if (!k) return std::vector<mint>(n + 1, 1);
	std::vector<mint> a(n + 1);
	if (n) a[1] = 1;
	std::vector<int> primes;
	for (int i = 2; i <= n; ++i) {
		if (a[i] == 0) {
			primes.push_back(i);
			a[i] = mint(i).pow(k);
		}
		for (int p : primes) {
			if (1LL * i * p > n) break;
			a[i * p] = a[i] * a[p];
			if (i % p == 0) break;
		}
	}
	return a;
}

#endif
