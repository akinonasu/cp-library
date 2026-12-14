#ifndef BINARY_MATRIX_WITH_K_ONES_HPP
#define BINARY_MATRIX_WITH_K_ONES_HPP

#include <algorithm>
#include <optional>
#include <vector>

[[nodiscard]] inline std::optional<std::vector<std::vector<int>>> binary_matrix_with_k_ones(int h, int w, long long k) {
	if (h < 0 || w < 0 || k < 0 || k > 1LL * h * w) return std::nullopt;
	std::vector<std::vector<int>> a(h);
	int col = 0;
	for (int i = 0; i < h; ++i) {
		a[i].resize(w);
		const int count = int(k / h) + (i < k % h);
		const int run = std::min(w - col, count);
		std::fill_n(a[i].begin() + col, run, 1);
		col += run;
		if (col == w) {
			col = count - run;
			std::fill_n(a[i].begin(), col, 1);
		}
	}
	return a;
}

#endif
