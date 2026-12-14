#ifndef CP_MATH_BELL_NUMBER_HPP
#define CP_MATH_BELL_NUMBER_HPP

#include "../fps/fps.hpp"
#include "../components/mint_factorials.hpp"
#include <cassert>
#include <vector>

[[nodiscard]] inline std::vector<mint> bell_number(int n) {
	assert(0 <= n && n < (1 << 22));
	fps f(n + 1), fact(n + 1);
	mint_detail::factorials(fact.data(), f.data(), n + 1);
	f[0] = 0;
	auto result = f.exp();
	for (int i = 0; i <= n; ++i) result[i] *= fact[i];
	return result;
}

#endif
