#ifndef STEINER_TRIPLE_SYSTEM_HPP
#define STEINER_TRIPLE_SYSTEM_HPP

#include <array>
#include <optional>
#include <vector>

[[nodiscard]] inline std::optional<std::vector<std::array<int, 3>>> steiner_triple_system(int n) {
	if (n < 0 || (n % 6 != 1 && n % 6 != 3)) return std::nullopt;
	std::vector<std::array<int, 3>> blocks;
	blocks.reserve(1ULL * n * (n - 1) / 6);
	const int m = n / 3;
	for (int x = 0; x < m; ++x) {
		if (m % 2 || x < m / 2) blocks.push_back({3 * x, 3 * x + 1, 3 * x + 2});
		else for (int i = 0; i < 3; ++i)
			blocks.push_back({n - 1, 3 * x + i, 3 * (x - m / 2) + (i + 1) % 3});
		for (int y = 0; y < x; ++y) {
			const int s = (x + y) % m;
			const int z = s / 2 + (s % 2) * ((m + 1) / 2);
			for (int i = 0; i < 3; ++i)
				blocks.push_back({3 * x + i, 3 * y + i, 3 * z + (i + 1) % 3});
		}
	}
	return blocks;
}

#endif
