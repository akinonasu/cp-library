#ifndef PFAFFIAN_HPP
#define PFAFFIAN_HPP

#include "../components/square_matrix_view.hpp"
#include <vector>

#if CP_GCC_X86
#pragma GCC push_options
#pragma GCC optimize("O3")
#endif

template <class M>
[[nodiscard]] auto pfaffian(M a) {
	using T = matrix_detail::entry_type<M>;
	static_assert(!std::is_integral_v<T>);
	const int n = matrix_detail::square_order(a);
	if (n & 1) return T(0);
	T result(1);
	for (int i = 0; i < n; i += 2) {
		const int j = i + 1;
		int p = j;
		while (p < n && a[i][p] == T(0)) ++p;
		if (p == n) return T(0);
		if (p != j) {
			result = -result;
			std::swap(a[i][j], a[i][p]);
			for (int k = j + 1; k < p; ++k) {
				T t = a[j][k];
				a[j][k] = -a[k][p];
				a[k][p] = -t;
			}
			a[j][p] = -a[j][p];
			for (int k = p + 1; k < n; ++k) std::swap(a[j][k], a[p][k]);
		}
		result *= a[i][j];
		if (j + 1 == n) break;
		T inv = T(1) / a[i][j];
		const T *u = a[i].data(), *v = a[j].data();
		for (int k = j + 1; k < n - 1; ++k) {
			if (u[k] == T(0) && v[k] == T(0)) continue;
			const matrix_detail::LinearCombination<T> add(v[k] * inv, -u[k] * inv);
			T *dst = a[k].data();
			for (int l = k + 1; l < n; ++l) dst[l] += add(u[l], v[l]);
		}
	}
	return result;
}

#if CP_GCC_X86
#pragma GCC pop_options
#endif

#endif
