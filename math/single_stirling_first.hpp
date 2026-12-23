#ifndef CP_MATH_SINGLE_STIRLING_FIRST_HPP
#define CP_MATH_SINGLE_STIRLING_FIRST_HPP

#include "stirling_number_first.hpp"
#include "../components/assert.hpp"
#include <algorithm>

[[nodiscard]] inline mint single_stirling_first(int n, int k, bool signed_values = true) {
	assert(n >= 0 && k >= 0 && n - k < (1 << 22));
	if (n == k) return 1;
	if (k > n || !k) return 0;
	const int d = n - k;
	const int sign = signed_values ? -1 : 1;
	if (d == 1) return mint(sign) * n * k / 2;
	if (d <= n / 8 || n >= (1 << 22)) {
		const auto &inv = fps_detail::Operations<mint>::inverses(d + 1);
		fps a(d + 1);
		mint ratio = 1;
		a[0] = 1;
		for (int i = 1; i <= d; ++i) {
			a[i] = signed_values && i % 2 ? -inv[i + 1] : inv[i + 1];
			ratio *= k + i;
		}
		return ratio * a.pow(k)[d];
	}
	if (k <= 8) {
		mint row[9]{};
		row[1] = 1;
		for (int i = 1; i < n; ++i) {
			const mint c = sign * i;
			for (int j = k; j >= 1; --j) row[j] = row[j - 1] + c * row[j];
		}
		return row[k];
	}
	const int m = n / 2;
	fps a = stirling_number_first(m, signed_values);
	auto b = taylor_shift(a, sign * m);
	if (n % 2) {
		b.push_back(1);
		const mint c = sign * (n - 1);
		for (int i = m; i; --i) b[i] = b[i - 1] + c * b[i];
		b[0] *= c;
	}
	mint result = 0;
	for (int i = std::max(1, k - (n - m)); i <= std::min(k, m); ++i) result += a[i] * b[k - i];
	return result;
}

#endif
