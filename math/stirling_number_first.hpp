#ifndef CP_MATH_STIRLING_NUMBER_FIRST_HPP
#define CP_MATH_STIRLING_NUMBER_FIRST_HPP

#include "../fps/taylor_shift.hpp"
#include "../components/assert.hpp"
#include <vector>

[[nodiscard]] inline std::vector<mint> stirling_number_first(int n, bool signed_values = true) {
	assert(0 <= n && n < (1 << 22));
	const int sign = signed_values ? -1 : 1;
	auto build = [&](auto &self, int len) -> fps {
		if (!len) return {1};
		if (len == 1) return {0, 1};
		auto a = self(self, len / 2);
		auto f = a * taylor_shift(a, sign * (len / 2));
		if (len % 2) {
			const mint c = sign * (len - 1);
			f.push_back(1);
			for (int i = len - 1; i > 0; --i) f[i] = f[i - 1] + c * f[i];
		}
		return f;
	};
	return build(build, n);
}

[[nodiscard]] inline std::vector<mint> stirling_number_first_fixed_k(int n, int k, bool signed_values = true) {
	assert(0 <= n && n < (1 << 22) && k >= 0);
	std::vector<mint> result(n + 1);
	if (k > n) return result;
	result[k] = 1;
	if (!k || k == n) return result;
	const int len = n - k + 1;
	const auto &inv = fps_detail::Operations<mint>::inverses(len);
	fps f(len);
	for (int i = 0; i < len; ++i) f[i] = signed_values && i % 2 ? -inv[i + 1] : inv[i + 1];
	auto g = f.pow(k);
	mint ratio = 1;
	for (int i = k + 1; i <= n; ++i) {
		ratio *= i;
		result[i] = g[i - k] * ratio;
	}
	return result;
}

#endif
