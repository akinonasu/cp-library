#ifndef CP_MATH_MATRIX_PRODUCT_HPP
#define CP_MATH_MATRIX_PRODUCT_HPP

#include "matrix.hpp"
#include "../components/matrix_winograd.hpp"
#include "../components/assert.hpp"
#include <cstring>

[[nodiscard]] inline Matrix<mint> matrix_product(const Matrix<mint> &a, const Matrix<mint> &b) {
	assert(a.cols() == b.rows());
#if CP_GCC_LINUX64
	const int n = a.rows(), k = a.cols(), m = b.cols();
	if (matrix_detail::winograd::fits(n, k, m) &&
		(!matrix_detail::avx512_product() || (std::min({n, k, m}) >= 192 && std::max({n, k, m}) >= 384))) {
		matrix_detail::winograd::Product<mint> plan(n, k, m);
		plan.left(a.data());
		plan.right(b.data());
		Matrix<mint> c(n, m);
		plan.multiply([&](int i, std::span<const unsigned> row) {
			std::memcpy(static_cast<void *>(c.data() + std::size_t(i) * m), row.data(), row.size_bytes());
		});
		return c;
	}
#endif
	return a * b;
}

#endif
