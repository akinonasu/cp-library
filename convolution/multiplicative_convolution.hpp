#ifndef MULTIPLICATIVE_CONVOLUTION_HPP
#define MULTIPLICATIVE_CONVOLUTION_HPP

#include "../components/modular_power_sequence.hpp"
#include <algorithm>
#include "../components/assert.hpp"
#include <cstdint>
#include <limits>
#include <vector>
#include <type_traits>

#include "../math/factorize.hpp"
#include "../components/convolution_dispatch.hpp"

#ifndef CP_MULTIPLICATIVE_CONVOLUTION_API
#define CP_MULTIPLICATIVE_CONVOLUTION_API 1

template <class T>
std::vector<T> multiplicative_convolution(const std::vector<T> &a, const std::vector<T> &b) {
	if (a.empty() || b.empty()) return {};
	assert(a.size() == b.size() && a.size() <= std::numeric_limits<std::uint32_t>::max() && is_prime(a.size()));
	std::uint32_t p = a.size();
	auto factors = factorize(p - 1);
	factors.erase(std::unique(factors.begin(), factors.end()), factors.end());
	auto power = [=](std::uint64_t x, std::uint32_t k) {
		std::uint64_t result = 1;
		for (; k; k >>= 1, x = x * x % p)
			if (k & 1) result = result * x % p;
		return result;
	};
	std::uint32_t root = 1;
	while (std::any_of(factors.begin(), factors.end(), [&](auto q) { return power(root, (p - 1) / q) == 1; })) ++root;
	std::vector<T> x(p - 1), y(&a == &b ? 0 : p - 1), result(p, T(0));
	if (p == 2) {
		T sum = b[0];
		sum += b[1];
		result[0] = a[0] * sum;
		result[0] += a[1] * b[0];
		result[1] = a[1] * b[1];
		return result;
	}
	const std::uint32_t half = (p - 1) / 2;
	auto powers = modular_power_sequence_detail::generate(half, root, p);
	for (std::uint32_t i = 0; i < half; ++i) {
		const auto j = powers[i];
		x[i] = a[j];
		x[i + half] = a[p - j];
		if (&a != &b) {
			y[i] = b[j];
			y[i + half] = b[p - j];
		}
	}
	auto product = &a == &b ? convolution(x, x) : convolution(x, y);
	for (std::uint32_t i = 0; i < half; ++i) {
		const auto j = powers[i];
		result[j] = product[i];
		result[j] += product[std::size_t(i) + 2 * half];
		result[p - j] = product[i + half];
		if (i + 1 != half) result[p - j] += product[std::size_t(i) + 3ULL * half];
	}
	T sum_a(0), sum_b(0);
	if constexpr (std::is_same_v<T, mint>) {
		std::uint64_t sa = 0, sb = 0;
		for (std::size_t i = 1; i < a.size(); ++i) sa += a[i].v;
		for (const T &v : b) sb += v.v;
		sum_a = mint::word(sa % mint::mod());
		sum_b = mint::word(sb % mint::mod());
	} else {
		for (std::size_t i = 1; i < a.size(); ++i) sum_a += a[i];
		for (const T &v : b) sum_b += v;
	}
	result[0] = a[0] * sum_b;
	result[0] += sum_a * b[0];
	return result;
}

#endif

#endif
