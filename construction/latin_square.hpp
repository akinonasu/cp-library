#ifndef LATIN_SQUARE_HPP
#define LATIN_SQUARE_HPP

#include <optional>
#include <vector>

[[nodiscard]] inline std::optional<std::vector<std::vector<int>>> latin_square(int n) {
	if (n < 0) return std::nullopt;
	std::vector<std::vector<int>> a(n);
	for (int i = 0; i < n; ++i) {
		a[i].resize(n);
		int x = i;
		for (auto &v : a[i]) {
			v = x;
			if (++x == n) x = 0;
		}
	}
	return a;
}

#endif
