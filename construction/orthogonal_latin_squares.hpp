#ifndef ORTHOGONAL_LATIN_SQUARES_HPP
#define ORTHOGONAL_LATIN_SQUARES_HPP

#include <optional>
#include <utility>
#include <vector>
#include "xor_complete_mapping.hpp"

[[nodiscard]] inline std::optional<std::pair<std::vector<std::vector<int>>, std::vector<std::vector<int>>>> orthogonal_latin_squares(int n) {
	if (n < 0 || n % 4 == 2) return std::nullopt;
	using Square = std::vector<std::vector<int>>;
	std::pair<Square, Square> result;
	if (!n) return result;
	const int q = n & -n, step = n == q ? 0 : 2 * q;
	auto p = xor_complete_mapping(q);
	auto &[a, b] = result;
	a.resize(n);
	b.resize(n);
	for (int i = 0; i < n; ++i) {
		a[i].resize(n);
		b[i].resize(n);
		const int offset = i % q;
		int x = i - offset, y = x;
		for (int j = 0; j < n; j += q) {
			for (int t = 0; t < q; ++t) {
				a[i][j + t] = x + (offset ^ t);
				b[i][j + t] = y + (offset ^ (*p)[t]);
			}
			x = x == n - q ? 0 : x + q;
			y = y >= n - step ? y - (n - step) : y + step;
		}
	}
	return result;
}

#endif
