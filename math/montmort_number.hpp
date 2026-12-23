#ifndef CP_MATH_MONTMORT_NUMBER_HPP
#define CP_MATH_MONTMORT_NUMBER_HPP

#include "mint.hpp"
#include "../components/barrett32.hpp"
#include "../components/assert.hpp"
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
	if (mod == 1) return a;
	const Barrett32 ring(mod);
	a[0] = 1;
	std::uint64_t i = 1;
	for (; i + 1 < a.size(); i += 2) {
		const auto pair = ring.reduce(i * (i + 1));
		const auto prev = std::uint64_t(a[i - 1]);
		a[i] = int(ring.reduce(prev * i + (mod - 1)));
		a[i + 1] = int(ring.reduce(prev * pair + i * (mod - 1)));
	}
	if (i < a.size()) a[i] = int(ring.reduce(std::uint64_t(a[i - 1]) * i + (mod - 1)));
	return a;
}

#endif
