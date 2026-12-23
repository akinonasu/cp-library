#ifndef CP_LIBRARY_CATALAN_NUMBER_HPP
#define CP_LIBRARY_CATALAN_NUMBER_HPP

#include "mint.hpp"
#include "../components/assert.hpp"
#include <cstdint>
#include <vector>

template <class Mint = mint>
[[nodiscard]] Mint catalan_number(int n, int k = 2) {
	assert(n >= 0 && k >= 1);
	if (n <= 1 || k == 1) return Mint(1);
	const std::int64_t offset = std::int64_t(k - 1) * n;
	Mint a(1), b(1);
	for (std::int64_t i = 2; i <= n; ++i) {
		a *= Mint(offset + i);
		b *= Mint(i);
	}
	return a / b;
}

template <class Mint = mint>
[[nodiscard]] std::vector<Mint> catalan_numbers(int n) {
	assert(n >= 0);
	std::vector<Mint> values(std::size_t(n) + 1);
	values[0] = Mint(1);
	Mint factorial(1);
	for (std::int64_t i = 1; i <= n; ++i) {
		values[i] = values[i - 1] * Mint(4 * i - 2);
		factorial *= Mint(i + 1);
	}
	Mint inverse = Mint(1) / factorial;
	for (std::int64_t i = n; i > 0; --i) {
		values[i] *= inverse;
		inverse *= Mint(i + 1);
	}
	return values;
}

#endif
