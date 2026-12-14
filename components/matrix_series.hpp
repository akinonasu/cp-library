#ifndef MATRIX_SERIES_HPP
#define MATRIX_SERIES_HPP

#include <bit>
#include <cstdint>

namespace matrix_detail {
template <class M>
M binary_sum(const M &a, std::uint64_t k) {
	if (!k) return M(a.rows());
	M sum = M::identity(a.rows());
	if (k == 1) return sum;
	sum += a;
	if (k == 2) return sum;
	M power = a * a;
	auto bit = std::bit_floor(k) >> 1;
	if (k & bit) {
		sum += power;
		if (bit == 1) return sum;
		power *= a;
	}
	for (bit >>= 1; bit > 1; bit >>= 1) {
		sum += power * sum;
		power *= power;
		if (k & bit) {
			sum += power;
			power *= a;
		}
	}
	if (k & 1) sum += power * (sum + power);
	else sum += power * sum;
	return sum;
}
}

#endif
