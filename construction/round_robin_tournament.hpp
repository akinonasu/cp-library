#ifndef ROUND_ROBIN_TOURNAMENT_HPP
#define ROUND_ROBIN_TOURNAMENT_HPP

#include <optional>
#include <utility>
#include <vector>

[[nodiscard]] inline std::optional<std::vector<std::vector<std::pair<int, int>>>> round_robin_tournament(int n) {
	if (n < 0) return std::nullopt;
	std::vector<std::vector<std::pair<int, int>>> rounds;
	if (n < 2) return rounds;
	const int m = n - (n % 2 == 0);
	rounds.resize(m);
	for (int i = 0; i < m; ++i) {
		auto &games = rounds[i];
		games.reserve(n / 2);
		if (n != m) games.emplace_back(i, m);
		int x = i, y = i;
		for (int j = 0; j < m / 2; ++j) {
			if (++x == m) x = 0;
			if (--y < 0) y = m - 1;
			games.emplace_back(x, y);
		}
	}
	return rounds;
}

#endif
