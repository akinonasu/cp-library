#ifndef CP_MATH_SINGLE_BELL_HPP
#define CP_MATH_SINGLE_BELL_HPP

#include "integer_power_table.hpp"
#include "../components/mint_factorials.hpp"
#include "../components/assert.hpp"
#include <vector>

[[nodiscard]] inline mint single_bell(int n) {
	assert(0 <= n && unsigned(n) < mint::mod());
	if (n < 2) return 1;
	auto powers = integer_power_table(n, n);
	std::vector<mint> fact(n + 1), inv(n + 1);
	mint_detail::factorials(fact.data(), inv.data(), n + 1);
	mint sum = 0, result = 0;
	for (int j = 0; j < n; ++j) {
		sum += j % 2 ? -inv[j] : inv[j];
		result += sum * inv[n - j] * powers[n - j];
	}
	return result;
}

#endif
