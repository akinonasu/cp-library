#ifndef CP_MATH_SINGLE_BERNOULLI_HPP
#define CP_MATH_SINGLE_BERNOULLI_HPP

#include "mint.hpp"
#include <algorithm>
#include <array>
#include <bit>
#include "../components/assert.hpp"
#include <vector>

namespace single_bernoulli_detail {
inline constexpr auto small_even = [] {
	constexpr unsigned p = mint::mod();
	unsigned long long choose[64] = {1, 1}, inv[64] = {0, 1}, b[63] = {1};
	std::array<unsigned, 32> result{};
	result[0] = 1;
	for (unsigned i = 2; i < 64; ++i) {
		inv[i] = p - p / i * inv[p % i] % p;
		for (unsigned j = i; j; --j) choose[j] = (choose[j] + choose[j - 1]) % p;
		unsigned long long sum = 0;
		for (unsigned j = 0; j + 1 < i; ++j) sum += choose[j] * b[j] % p;
		b[i - 1] = (p - sum % p) * inv[i] % p;
		if (i % 2) result[i / 2] = unsigned(b[i - 1]);
	}
	return result;
}();

#if CP_GCC_X86
[[gnu::optimize("O3")]]
#endif
inline void prime_powers(mint* a, const int* idx, int count, int n) {
	mint x[64], y[64];
	for (int i = 0; i < count; ++i) x[i] = y[i] = mint::raw(2 * idx[i] + 1);
	for (int bit = std::bit_floor(unsigned(n)) / 2; bit; bit >>= 1) {
		for (int i = 0; i < 64; ++i) y[i] *= y[i];
		if (n & bit) for (int i = 0; i < 64; ++i) y[i] *= x[i];
	}
	for (int i = 0; i < count; ++i) a[idx[i]] = y[i];
}

inline std::vector<mint> odd_powers(int m, int n) {
	std::vector<mint> a((m + 1) / 2);
	a[0] = 1;
	std::vector<int> primes;

	for (int l = 3; l <= m; l *= 3) {
		const int r = std::min(3 * l - 2, m);
		for (int i = l; i <= r && 1LL * i * i <= m; i += 2)
			if (!a[i / 2].v) primes.push_back(i);
		int idx[64], count = 0;
		for (int i = l; i <= r; i += 2) {
			idx[count] = i / 2;
			count += a[i / 2].v == 0;
			if (count == 64) {
				prime_powers(a.data(), idx, count, n);
				count = 0;
			}
		}
		if (count >= 12) prime_powers(a.data(), idx, count, n);
		else for (int i = 0; i < count; ++i) a[idx[i]] = mint::raw(2 * idx[i] + 1).pow(n);
		for (int i = l; i <= r && i <= m / 3; i += 2) {
			if (i > m / 5) {
				a[3 * i / 2] = a[i / 2] * a[1];
				continue;
			}
			for (int p : primes) {
				if (1LL * p * i > m) break;
				a[p * i / 2] = a[i / 2] * a[p / 2];
				if (i % p == 0) break;
			}
		}
	}
	return a;
}

#if CP_GCC_X86
[[gnu::optimize("O3")]]
#endif
inline mint interpolate(int m, const mint* powers, const mint* two) {
	constexpr int lanes = 16;
	const int len = m / lanes / 2 * 2;
	mint prefix = 0, weight = mint::word(mint::reduce(m)), numerator = 0, denominator = 1;
	mint sum[lanes], w[lanes], num[lanes], coeff[lanes], den[lanes];
	for (int j = 0; j < lanes; ++j) w[j] = den[j] = 1;
	for (int i = 1; i <= len; ++i) {
		mint x[lanes];
		if (i & 1) {
			for (int j = 0; j < lanes; ++j) x[j] = powers[(j * len + i) / 2];
		} else {
			for (int j = 0; j < lanes; ++j) {
				int k = j * len + i;
				int t = std::countr_zero(unsigned(k));
				x[j] = powers[k >> (t + 1)] * two[t];
			}
		}
		for (int j = 0; j < lanes; ++j) {
			int k = j * len + i;
			mint factor = mint::word(k) * mint::word(m + k);
			num[j] = num[j] * factor + w[j] * (sum[j] + sum[j] + x[j]);
			coeff[j] = coeff[j] * factor + w[j];
			den[j] *= factor;
			w[j] *= mint::word(k) * mint::word(mint::mod() + k - m);
			sum[j] += x[j];
		}
	}
	for (int j = 0; j < lanes; ++j) {
		numerator = numerator * den[j] + weight * (num[j] + (prefix + prefix) * coeff[j]);
		denominator *= den[j];
		weight *= w[j];
		prefix += sum[j];
	}
	for (int i = lanes * len + 1; i <= m; ++i) {
		int t = std::countr_zero(unsigned(i));
		mint power = powers[i >> (t + 1)] * two[t];
		mint factor = mint::word(i) * mint::word(m + i);
		numerator = numerator * factor + weight * (prefix + prefix + power);
		denominator *= factor;
		weight *= mint::word(i) * mint::word(mint::mod() + i - m);
		prefix += power;
	}
	return numerator / denominator;
}
}

[[nodiscard]] inline mint single_bernoulli(int n) {
	assert(0 <= n && unsigned(n) < mint::mod() - 1);
	if (n == 1) return mint::raw((mint::mod() - 1) / 2);
	if (n % 2) return 0;
	if (n < 64) return mint::raw(single_bernoulli_detail::small_even[n / 2]);

	const int m = n / 2 + 1;
	const auto powers = single_bernoulli_detail::odd_powers(m, n);
	mint two[std::bit_width(mint::mod())];
	two[0] = 1;
	two[1] = mint(2).pow(n);
	for (int i = 2; (1 << i) <= m; ++i) two[i] = two[i - 1] * two[1];
	return single_bernoulli_detail::interpolate(m, powers.data(), two);
}

#endif
