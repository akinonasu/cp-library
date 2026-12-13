#ifndef DERANGEMENT_HPP
#define DERANGEMENT_HPP

#include <optional>
#include <vector>

[[nodiscard]] inline std::optional<std::vector<int>> derangement(int n) {
	if (n < 0 || n == 1) return std::nullopt;
	std::vector<int> p(n);
	for (int i = 1; i < n; ++i) p[i - 1] = i;
	return p;
}

#endif
