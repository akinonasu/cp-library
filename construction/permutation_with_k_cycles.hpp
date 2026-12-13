#ifndef PERMUTATION_WITH_K_CYCLES_HPP
#define PERMUTATION_WITH_K_CYCLES_HPP

#include <optional>
#include <vector>

[[nodiscard]] inline std::optional<std::vector<int>> permutation_with_k_cycles(int n, int k) {
	if (k < 0 || k > n || (!k && n)) return std::nullopt;
	std::vector<int> p(n);
	if (n) {
		for (int i = 0; i < n - k; ++i) p[i] = i + 1;
		for (int i = n - k + 1; i < n; ++i) p[i] = i;
	}
	return p;
}

#endif
