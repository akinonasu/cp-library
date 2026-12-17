#ifndef CP_LIBRARY_TWO_SQUARE_SUM_HPP
#define CP_LIBRARY_TWO_SQUARE_SUM_HPP

#include "factorize.hpp"
#include "gaussian_integer.hpp"
#include "mod_sqrt.hpp"
#include <bit>
#include <cstdint>
#include <utility>
#include <vector>

namespace two_square_sum_detail {
inline GaussianInteger split_prime(std::uint64_t p) {
	std::uint64_t a = p, b = *mod_sqrt(p - 1, p), u = 0, v = 1;
	while (__uint128_t(b) * b > p) {
		const auto r = a % b, w = u + a / b * v;
		a = b, b = r, u = v, v = w;
	}
	return {std::int64_t(b), std::int64_t(v)};
}
}

inline std::vector<std::pair<std::uint64_t, std::uint64_t>> two_square_sum(std::uint64_t n) {
	using G = GaussianInteger;
	if (!n) return { {0, 0} };
	const int twos = std::countr_zero(n);
	n >>= twos;
	if (n % 4 == 3) return {};
	const auto factors = factorize_count(n);
	std::uint64_t scale = std::uint64_t(1) << (twos / 2);
	std::size_t count = 1;
	bool square = !(twos & 1);
	for (auto [p, e] : factors) {
		if (p % 4 == 3) {
			if (e & 1) return {};
			for (int j = 0; j < e / 2; ++j) scale *= p;
		} else {
			count *= e + 1;
			if (e & 1) square = false;
		}
	}
	std::vector<std::pair<std::uint64_t, std::uint64_t>> result;
	result.reserve(count + square);
	result.emplace_back(scale, twos & 1 ? scale : 0);
	bool mirror = false;
	std::vector<G> powers;
	for (auto [p, e] : factors) {
		if (p % 4 == 3) continue;
		const auto z = two_square_sum_detail::split_prime(p);
		const int first = !mirror && (e & 1) ? (e + 1) / 2 : 0;
		if (first) mirror = true;
		powers.resize(e + 1);
		powers[0] = {1, 0};
		for (int j = 1; j <= e; ++j) powers[j] = powers[j - 1] * z;
		const auto size = result.size();
		for (int j = e; j >= first; --j) {
			const auto w = powers[j] * powers[e - j].conj();
			for (std::size_t k = 0; k < size; ++k) {
				const auto [x, y] = result[k];
				const auto t = (G{G::Int(x), G::Int(y)} * w).canonical();
				if (j != first) result.emplace_back(t.x, t.y);
				else result[k] = {t.x, t.y};
			}
		}
	}
	if (mirror)
		for (std::size_t k = 0; k < count / 2; ++k) {
			auto [x, y] = result[k];
			result.emplace_back(y, x);
		}
	if (square)
		for (auto [x, y] : result)
			if (!y) {
				result.emplace_back(0, x);
				break;
			}
	return result;
}

#endif
