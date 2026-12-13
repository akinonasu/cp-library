#ifndef HADAMARD_MATRIX_HPP
#define HADAMARD_MATRIX_HPP

#include "../math/is_prime_light.hpp"
#include <optional>
#include <vector>

[[nodiscard]] inline std::optional<std::vector<std::vector<int>>> hadamard_matrix(int n) {
	if (n <= 0) return std::nullopt;
	int m = n;
	while (m > 1 && (m % 4 || !is_prime(m - 1))) {
		if (m % 2) return std::nullopt;
		m /= 2;
	}
	std::vector<std::vector<int>> a(n, std::vector<int>(n, 1));
	if (m > 1) {
		const int p = m - 1;
		std::vector<int> sign(p, -1);
		for (int x = 1; x < p; ++x) sign[1LL * x * x % p] = 1;
		for (int i = 1; i < m; ++i)
			for (int j = 1; j < m; ++j) a[i][j] = sign[j >= i ? j - i : p - (i - j)];
	}
	for (; m < n; m *= 2) {
		for (int i = 0; i < m; ++i) {
			for (int j = 0; j < m; ++j) {
				a[i + m][j] = a[i][j + m] = a[i][j];
				a[i + m][j + m] = -a[i][j];
			}
		}
	}
	return a;
}

#endif
