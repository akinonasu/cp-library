#ifndef CP_MATH_SINGLE_STIRLING_SECOND_HPP
#define CP_MATH_SINGLE_STIRLING_SECOND_HPP

#include "integer_power_table.hpp"
#include "../components/mint_factorials.hpp"
#include "../fps/fps.hpp"
#include "../components/assert.hpp"
#include <vector>

[[nodiscard]] inline mint single_stirling_second(long long n, int k) {
	assert(n >= 0 && k >= 0 && unsigned(k) < mint::mod());
	if (k > n) return 0;
	if (n == k || k == 1) return 1;
	if (!k) return 0;
	if (n - k == 1) return mint(k) * (k + 1LL) / 2;
	if (n - k <= k / 16 && n - k < (1 << 22)) {
		const int d = int(n - k);
		fps a(d + 1);
		mint fac = 1, ratio = 1;
		for (int i = 1; i <= d; ++i) {
			fac *= i + 1;
			ratio *= k + 1LL * i;
		}
		a[d] = fac.inv();
		for (int i = d; i; --i) a[i - 1] = a[i] * (i + 1);
		return ratio * a.pow(k)[d];
	}
	const auto powers = integer_power_table(k, int((n - 1) % (mint::mod() - 1)) + 1);
	std::vector<mint> fact(k + 1), inv(k + 1);
	mint_detail::factorials(fact.data(), inv.data(), k + 1);
	mint result = 0;
	for (int i = 1; i <= k; ++i) {
		const mint term = powers[i] * inv[i] * inv[k - i];
		result += (k - i) % 2 ? -term : term;
	}
	return result;
}

#endif
