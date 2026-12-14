#ifndef LANGFORD_PAIRING_HPP
#define LANGFORD_PAIRING_HPP

#include <optional>
#include <vector>

[[nodiscard]] inline std::optional<std::vector<int>> langford_pairing(int n) {
	if (n < 0 || n % 4 == 1 || n % 4 == 2) return std::nullopt;
	std::vector<int> a;
	if (!n) return a;
	a.reserve(2ULL * n);
	const int m = n / 4 + n % 2;
	const int top = n - (n % 2 == 0);
	auto run = [&](int first, int step) {
		for (int i = 0; i < m - 1; ++i) a.push_back(first + step * i);
	};
	run(top - 3, -2);
	a.push_back(top - 1);
	run(2 * m - 3, -2);
	a.push_back(top);
	run(1, 2);
	run(2 * m, 2);
	a.push_back(n % 2 ? 2 * m - 1 : n);
	run(top - 2, -2);
	a.push_back(top - 1);
	run(2 * m - 2, -2);
	a.push_back(2 * m - 1);
	a.push_back(top);
	run(2, 2);
	run(2 * m + 1, 2);
	if (!(n % 2)) {
		a.push_back(2 * m - 1);
		a.push_back(n);
	}
	return a;
}

#endif
