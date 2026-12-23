#ifndef CP_MATH_STIRLING_NUMBER_SECOND_HPP
#define CP_MATH_STIRLING_NUMBER_SECOND_HPP

#include "integer_power_table.hpp"
#include "../fps/fps.hpp"
#include "../components/mint_factorials.hpp"
#include "../components/assert.hpp"
#include <vector>

[[nodiscard]] inline std::vector<mint> stirling_number_second(int n) {
	assert(0 <= n && n < (1 << 22));
	fps a(n + 1), b(n + 1);
	mint_detail::factorials(a.data(), b.data(), n + 1);
	const auto powers = integer_power_table(n, n);
	for (int i = 0; i <= n; ++i) {
		a[i] = powers[i] * b[i];
		if (i % 2) b[i] = -b[i];
	}
	auto result = a * b;
	result.resize(n + 1);
	return result;
}

[[nodiscard]] inline std::vector<mint> stirling_number_second_fixed_k(int n, int k) {
	assert(0 <= n && n < (1 << 22) && k >= 0);
	std::vector<mint> result(n + 1);
	if (k > n) return result;
	result[k] = 1;
	if (!k || k == n) return result;
	const int len = n - k + 1;
	fps f(len);
	mint fac = 1;
	for (int i = 2; i <= len; ++i) fac *= i;
	f[len - 1] = fac.inv();
	for (int i = len - 1; i > 0; --i) f[i - 1] = f[i] * (i + 1);
	auto g = f.pow(k);
	mint ratio = 1;
	for (int i = k + 1; i <= n; ++i) {
		ratio *= i;
		result[i] = g[i - k] * ratio;
	}
	return result;
}

#endif
