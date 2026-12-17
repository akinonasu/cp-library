#ifndef DETERMINANT_MOD_HPP
#define DETERMINANT_MOD_HPP

#include "../components/barrett32.hpp"
#include "../components/square_matrix_view.hpp"
#include <algorithm>
#include <vector>

#if CP_GCC_X86
#pragma GCC push_options
#pragma GCC optimize("O3")
#endif

namespace matrix_detail {
inline void subtract_row(std::uint32_t *dst, const std::uint32_t *src, int n, std::uint32_t q, Barrett32 bar) {
	using U = std::uint32_t;
	using W = std::uint64_t;
	const U m = bar.mod, x = m - q;
	if (m <= (U(1) << 30)) {
		const U reciprocal = (W(x) << 32) / m;
		for (int i = 0; i < n; ++i) {
			U v = dst[i] + x * src[i] - U((W(reciprocal) * src[i]) >> 32) * m;
			v = std::min(v, v - m);
			dst[i] = std::min(v, v - m);
		}
	} else {
		for (int i = 0; i < n; ++i) dst[i] = bar.reduce(dst[i] + W(x) * src[i]);
	}
}

template <class M, class F>
std::uint32_t determinant_mod(const M &a, std::uint32_t m, F value) {
	const int n = square_order(a);
	assert(m > 0);
	if (m == 1) return 0;
	Barrett32 bar(m);
	std::vector<std::vector<std::uint32_t>> rows(n);
	for (int i = 0; i < n; ++i) {
		rows[i].resize(n);
		for (int j = 0; j < n; ++j) rows[i][j] = value(a[i][j]);
	}
	std::uint32_t result = 1;
	for (int i = 0; i < n; ++i) {
		auto &pivot = rows[i];
		for (int j = i + 1; j < n; ++j) {
			auto &row = rows[j];
			while (row[i]) {
				if (!pivot[i] || pivot[i] > row[i]) {
					pivot.swap(row);
					result = m - result;
					if (!row[i]) break;
				}
				std::uint32_t q = row[i] / pivot[i];
				row[i] -= q * pivot[i];
				subtract_row(row.data() + i + 1, pivot.data() + i + 1, n - i - 1, q, bar);
			}
		}
		result = bar.mul(result, pivot[i]);
		if (!result) return 0;
	}
	return result;
}
}

template <class M>
[[nodiscard]] std::uint32_t determinant_mod(const M &a, std::uint32_t m) {
	using T = matrix_detail::entry_type<M>;
	static_assert(std::is_integral_v<T> && sizeof(T) <= 8);
	return matrix_detail::determinant_mod(a, m, [m](T x) {
		if constexpr (std::is_signed_v<T>) {
			auto r = std::int64_t(x) % m;
			return std::uint32_t(r < 0 ? r + m : r);
		} else return std::uint32_t(x < m ? x : x % m);
	});
}

template <class M>
[[nodiscard]] auto determinant_mod(const M &a) {
	using T = matrix_detail::entry_type<M>;
	return T::raw(matrix_detail::determinant_mod(a, T::mod(), [](T x) { return x.val(); }));
}

#if CP_GCC_X86
#pragma GCC pop_options
#endif

#endif
