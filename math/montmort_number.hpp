#ifndef CP_MATH_MONTMORT_NUMBER_HPP
#define CP_MATH_MONTMORT_NUMBER_HPP

#include "mint.hpp"
#include <cassert>
#include <cstddef>
#include <vector>

template<class T = mint>
[[nodiscard]] std::vector<T> montmort_number(int n) {
	assert(n >= 0);
	std::vector<T> a(std::size_t(n) + 1);
	a[0] = T(1);
	for (std::size_t i = 1; i < a.size(); ++i) a[i] = a[i - 1] * T(i) + (i % 2 ? -T(1) : T(1));
	return a;
}

[[nodiscard]] inline std::vector<int> montmort_number(int n, int mod) {
	assert(n >= 0 && mod > 0);
	std::vector<int> a(std::size_t(n) + 1);
	a[0] = 1 % mod;
	for (std::size_t i = 1; i < a.size(); ++i)
		a[i] = int((1LL * a[i - 1] * int(i) + (i % 2 ? mod - 1 : 1)) % mod);
	return a;
}

#endif
