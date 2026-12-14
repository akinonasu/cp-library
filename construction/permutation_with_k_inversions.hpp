#ifndef PERMUTATION_WITH_K_INVERSIONS_HPP
#define PERMUTATION_WITH_K_INVERSIONS_HPP

#include <optional>
#include <vector>

[[nodiscard]] inline std::optional<std::vector<int>> permutation_with_k_inversions(int n, long long k) {
	if (n < 0 || k < 0 || k > 1LL * n * (n - 1) / 2) return std::nullopt;
	std::vector<int> p;
	p.reserve(n);
	while (n && k >= n - 1) {
		p.push_back(--n);
		k -= n;
	}
	if (n) p.push_back(int(k));
	for (int i = 0; i < n; ++i) if (i != k) p.push_back(i);
	return p;
}

#endif
