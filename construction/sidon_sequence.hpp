#ifndef SIDON_SEQUENCE_HPP
#define SIDON_SEQUENCE_HPP

#include "../math/is_prime_light.hpp"
#include <optional>
#include <vector>

[[nodiscard]] inline std::optional<std::vector<unsigned long long>> sidon_sequence(int n) {
	if (n < 0) return std::nullopt;
	unsigned long long p = n < 3 ? 3 : n | 1;
	while (!is_prime(p)) p += 2;
	std::vector<unsigned long long> a(n);
	unsigned long long square = 0;
	for (unsigned long long i = 0; i < a.size() && i <= p / 2; ++i) {
		a[i] = 2 * p * i + square;
		if (p - i < a.size()) a[p - i] = 2 * p * (p - i) + square;
		square += 2 * i + 1;
		if (square >= p) square -= p;
	}
	return a;
}

#endif
