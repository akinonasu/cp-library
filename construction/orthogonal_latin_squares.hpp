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
	const int q = n & -n, m = n / q;
	auto p = xor_complete_mapping(q);
	auto &[a, b] = result;
	a.resize(n);
	b.resize(n);
	for (int i = 0; i < n; ++i) {
		a[i].resize(n);
		b[i].resize(n);
		for (int j = 0; j < n; ++j) {
			a[i][j] = int((i / q + 1LL * (j / q)) % m) * q + ((i % q) ^ (j % q));
			b[i][j] = int((i / q + 2LL * (j / q)) % m) * q + ((i % q) ^ (*p)[j % q]);
		}
	}
	return result;
}

#endif
