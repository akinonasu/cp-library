#ifndef CP_MATH_MATRIX_INVERSE_HPP
#define CP_MATH_MATRIX_INVERSE_HPP

#include "matrix.hpp"
#include "mint.hpp"
#include "../components/matrix_winograd_inverse.hpp"
#include <algorithm>
#include "../components/assert.hpp"
#include <optional>
#include <vector>

[[nodiscard]] inline std::optional<Matrix<mint>> matrix_inverse(const Matrix<mint>& a) {
	assert(a.rows() == a.cols());
	const int n = a.rows();
	std::vector<int> column;
	auto nonzero = [](mint x) { return x != mint(0); };
	for (int i = 0; i < n; ++i) {
		const auto* row = a.data() + std::size_t(i) * n;
		const auto* first = std::find_if(row, row + n, nonzero);
		if (first == row + n) return std::nullopt;
		if (std::any_of(first + 1, row + n, nonzero)) break;
		column.push_back(int(first - row));
	}
	if (int(column.size()) == n) {
		std::vector<bool> used(n);
		Matrix<mint> result(n);
		for (int i = 0; i < n; ++i) {
			int j = column[i];
			if (used[j]) return std::nullopt;
			used[j] = true;
			result(j, i) = a(i, j).inv();
		}
		return result;
	}
#if CP_GCC_LINUX64
	if (n >= 128 && n <= 8192 && field_detail::avx2()) {
		matrix_detail::winograd::Inverse plan(n);
		if (plan.padded() <= n + n / 8) return plan.apply(a);
	}
#endif
	return a.inverse();
}

#endif
