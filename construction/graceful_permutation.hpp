#ifndef GRACEFUL_PERMUTATION_HPP
#define GRACEFUL_PERMUTATION_HPP

#include <optional>
#include <vector>

[[nodiscard]] inline std::optional<std::vector<int>> graceful_permutation(int n) {
	if (n < 0) return std::nullopt;
	std::vector<int> p(n);
	for (int i = 0; i < n; ++i) p[i] = i % 2 ? n - 1 - i / 2 : i / 2;
	return p;
}

#endif
