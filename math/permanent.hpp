#ifndef PERMANENT_HPP
#define PERMANENT_HPP

#include "../components/square_matrix_view.hpp"
#include <bit>
#include <cstdint>
#include <vector>

template <class M>
[[nodiscard]] auto permanent(const M &a) {
	using T = matrix_detail::entry_type<M>;
	const int n = matrix_detail::square_order(a);
	assert(n < 64);
	if (!n) return T(1);
	std::vector<T> sums(n, T(0));
	T result(0);
	for (std::uint64_t i = 1; i < (std::uint64_t(1) << n); ++i) {
		const int row = std::countr_zero(i);
		if ((i >> row) & 2) {
			for (int j = 0; j < n; ++j) sums[j] -= a[row][j];
		} else {
			for (int j = 0; j < n; ++j) sums[j] += a[row][j];
		}
		T product = sums[0];
		for (int j = 1; j < n; ++j) product *= sums[j];
		if ((i ^ n) & 1) result -= product;
		else result += product;
	}
	return result;
}

#endif
