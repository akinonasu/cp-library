#ifndef CP_MATH_SINGLE_MONTMORT_HPP
#define CP_MATH_SINGLE_MONTMORT_HPP

#include "mint.hpp"
#include "../components/barrett32.hpp"
#include "../components/mint_convolution.hpp"
#include "../components/mint_factorials.hpp"
#include <algorithm>
#include "../components/assert.hpp"
#include <vector>

[[nodiscard]] inline mint single_montmort(long long n) {
	assert(n >= 0);
	const int r = int(n % mint::mod());
	mint value = 1;
	int start = 0;
	if (r >= 16384) {
		int step = 1;
		while (4LL * step * step < r) step *= 2;
		const int blocks = r / step, size = std::max(2 * step + 2, blocks);
		std::vector<mint> fact(size), inv(size);
		mint_detail::factorials(fact.data(), inv.data(), size);

		std::vector<mint> scale{-1, -2}, offset{1, 1};
		auto extend = [&](int degree, int length) {
			if (length <= degree + 1) return;
			std::vector<mint> kernel(length - 1);
			for (int i = 1; i < length; ++i) kernel[i - 1] = fact[i - 1] * inv[i];
			for (auto *v : {&scale, &offset}) {
				std::vector<mint> weights(degree + 1);
				for (int i = 0; i <= degree; ++i) {
					mint w = (*v)[i] * inv[i] * inv[degree - i];
					weights[i] = (degree - i) % 2 ? -w : w;
				}
				auto sums = mint_convolution_detail::multiply(weights, kernel);
				v->resize(length);
				for (int i = degree + 1; i < length; ++i)
					(*v)[i] = sums[i - 1] * fact[i] * inv[i - degree - 1];
			}
		};
		for (int d = 1; d < step; d *= 2) {
			extend(d, 4 * d + 2);
			for (int j = 0; j <= 2 * d; ++j) {
				offset[j] = offset[2 * j] * scale[2 * j + 1] + offset[2 * j + 1];
				scale[j] = scale[2 * j] * scale[2 * j + 1];
			}
			offset.resize(2 * d + 1);
			scale.resize(2 * d + 1);
		}
		extend(step, blocks);
		for (int i = 0; i < blocks; ++i) value = scale[i] * value + offset[i];
		start = blocks * step;
	}
	for (int i = start + 1; i <= r; ++i) value = 1 - mint::raw(i) * value;
	return n % 2 ? -value : value;
}

[[nodiscard]] inline int single_montmort(long long n, int mod) {
	assert(n >= 0 && mod > 0);
	if (mod == 1) return 0;
	if (unsigned(mod) == mint::mod()) return int(single_montmort(n).val());
	const Barrett32 ring(mod);
	const int r = int(n % mod);
	unsigned value = 1;
	for (int i = 1; i <= r; ++i) value = ring.reduce(1ULL * i * value + (i % 2 ? mod - 1 : 1));
	return (n - r) % 2 && value ? mod - int(value) : int(value);
}

#endif
