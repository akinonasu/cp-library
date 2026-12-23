#ifndef CP_MATH_SINGLE_PARTITION_HPP
#define CP_MATH_SINGLE_PARTITION_HPP

#include "../fps/fps.hpp"
#include "../components/assert.hpp"

[[nodiscard]] inline mint single_partition(int n) {
	assert(0 <= n && n < (1 << 23));
	const int m = n / 2;
	fps denominator(m + 1);
	auto pentagonal = [&](auto visit) {
		visit(0, mint(1));
		for (int j = 1; ; ++j) {
			const int i = j * (3 * j - 1) / 2;
			if (i > n) break;
			const mint sign = j % 2 ? -1 : 1;
			visit(i, sign);
			if (i + j <= n) visit(i + j, sign);
		}
	};
	pentagonal([&](int i, mint sign) {
		if (i > m) return;
		denominator[i] += sign;
		mint term = -sign - sign;
		for (int j = 1; i + j * j <= m; ++j) {
			denominator[i + j * j] += term;
			term = -term;
		}
	});
	const auto inv = denominator.inv();
	mint result = 0;
	pentagonal([&](int i, mint sign) {
		if (i % 2 == n % 2) result += sign * inv[(n - i) / 2];
	});
	return n % 2 ? -result : result;
}

#endif
