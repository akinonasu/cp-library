#ifndef CP_MATH_BERNOULLI_NUMBER_HPP
#define CP_MATH_BERNOULLI_NUMBER_HPP

#include "../fps/fps.hpp"
#include "../components/mint_factorials.hpp"
#include "../components/assert.hpp"
#include <vector>

[[nodiscard]] inline std::vector<mint> bernoulli_number(int n) {
	assert(0 <= n && n < (1 << 22));
	const int m = n / 2;
	fps result(n + 1), f(2 * m + 2), fact(2 * m + 2);
	mint_detail::factorials(fact.data(), f.data(), 2 * m + 2);
	for (int i = 0; i <= m; ++i) f[i] = f[2 * i + 1];
	f.resize(m + 1);
	auto h = f.inv();
	mint product = 1, power = 1;
	for (int i = 0; i <= m; ++i) {
		result[2 * i] = product * h[i] * fact[2 * i];
		f[i] = 2 - power;
		product *= f[i];
		power += power;
		power += power;
	}
	product = product.inv();
	for (int i = m; i >= 0; --i) {
		result[2 * i] *= product;
		product *= f[i];
	}
	if (n) result[1] = mint::raw((mint::mod() - 1) / 2);
	return result;
}

#endif
