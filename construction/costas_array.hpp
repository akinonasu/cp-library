#ifndef COSTAS_ARRAY_HPP
#define COSTAS_ARRAY_HPP

#include "../math/is_prime_light.hpp"
#include <optional>
#include <vector>

[[nodiscard]] inline std::optional<std::vector<int>> costas_array(int n) {
	if (n < 0) return std::nullopt;
	if (!n) return std::vector<int>{};
	using U = unsigned long long;
	U p = U(n) + 1;
	if (!is_prime(p)) ++p;
	if (!is_prime(p)) return std::nullopt;
	std::vector<U> factors;
	U t = p - 1;
	for (U d = 2; d * d <= t; ++d) {
		if (t % d) continue;
		factors.push_back(d);
		do t /= d; while (t % d == 0);
	}
	if (t > 1) factors.push_back(t);
	auto primitive = [&](U g) {
		for (U d : factors) {
			U a = g, r = 1;
			for (U e = (p - 1) / d; e; e /= 2) {
				if (e & 1) r = r * a % p;
				a = a * a % p;
			}
			if (r == 1) return false;
		}
		return true;
	};
	U g = 1;
	while (!primitive(g)) ++g;
	const U offset = p - n;
	U x = offset == 1 ? 1 : g;
	std::vector<int> a(n);
	for (auto &v : a) {
		v = int(x - offset);
		x = x * g % p;
	}
	return a;
}

#endif
