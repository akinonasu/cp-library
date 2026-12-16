#ifndef HAFNIAN_HPP
#define HAFNIAN_HPP

#include "../components/square_matrix_view.hpp"
#include "../fps/set_power_series.hpp"
#include <bit>
#include <cstddef>
#include <vector>

#if CP_GCC_X86
#pragma GCC push_options
#pragma GCC optimize("O3")
#endif

template <class M>
[[nodiscard]] auto hafnian(const M &a) {
	using T = matrix_detail::entry_type<M>;
	using Mask = std::size_t;
	const int n = matrix_detail::square_order(a);
	if (n & 1) return T(0);
	assert(n / 2 < std::numeric_limits<Mask>::digits);
	assert(!n || (Mask(1) << (n / 2)) <= std::vector<T>().max_size() / n);
	std::vector<T> cycles(Mask(1) << (n / 2), T(0));
	for (int k = 0; k < n; k += 2) {
		const Mask size = Mask(1) << (k / 2);
		T *cycle = cycles.data() + size;
		cycle[0] = a[k][k + 1];
		std::vector<T> path(size * k, T(0));
		for (int i = 0; i < k; ++i) path[(Mask(1) << (i / 2)) * k + i] = a[i ^ 1][k];
		for (Mask mask = 1; mask < size; ++mask) {
			const T *dp = path.data() + mask * k;
			for (Mask from = mask; from; from &= from - 1) {
				const int i = 2 * std::countr_zero(from);
				const matrix_detail::LinearCombination<T> add(dp[i], dp[i + 1]);
				const T *u = a[i].data(), *v = a[i + 1].data();
				cycle[mask] += add(u[k + 1], v[k + 1]);
				for (Mask to = size - 1 - mask; to; to &= to - 1) {
					const int j = 2 * std::countr_zero(to);
					T *next = path.data() + (mask | (to & -to)) * k + j;
					next[0] += add(u[j + 1], v[j + 1]);
					next[1] += add(u[j], v[j]);
				}
			}
		}
	}
	return sps_exp(cycles).back();
}

#if CP_GCC_X86
#pragma GCC pop_options
#endif

#endif
