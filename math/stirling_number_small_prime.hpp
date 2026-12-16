#ifndef CP_MATH_STIRLING_NUMBER_SMALL_PRIME_HPP
#define CP_MATH_STIRLING_NUMBER_SMALL_PRIME_HPP

#include "../components/prime_binomial_table.hpp"
#include <algorithm>
#include <cstddef>
#include <cstdint>
#include <stdexcept>
#include <vector>

class StirlingNumberSmallPrime {
	using U = std::uint32_t;
	using W = std::uint64_t;
	using I = std::int64_t;
	U p;
	prime_binomial_detail::Table binomial;
	std::vector<std::uint16_t> table;

	static U checked(int prime) {
		if (prime < 2 || prime > 65535) throw std::invalid_argument("StirlingNumberSmallPrime modulus");
		return U(prime);
	}
	static std::size_t offset(U n) { return std::size_t(n) * (n + 1) / 2; }

public:
	explicit StirlingNumberSmallPrime(int prime) : p(checked(prime)), binomial(p, p - 1), table(offset(p)) {
		const U reciprocal = U((W(1) << 32) / p);
		table[0] = 1;
		for (U n = 1; n < p; ++n) {
			auto *curr = table.data() + offset(n);
			const auto *prev = curr - n;
			for (U k = 1; k < n; ++k) {
				const U value = prev[k - 1] + k * prev[k];
				const U r = value - U(W(value) * reciprocal >> 32) * p;
				curr[k] = std::uint16_t(std::min(r, r - p));
			}
			curr[n] = 1;
		}
	}
	[[nodiscard]] int mod() const { return int(p); }
	[[nodiscard]] int first(I n, I k, bool signed_values = true) const {
		if (k < 0 || k > n) return 0;
		if (n == k) return 1;
		const I groups = n / p;
		const U row = U(n % p);
		if (k < groups + (row != 0)) return 0;
		const I chosen = (k - groups - (row != 0)) / (p - 1);
		const U column = U(k - groups - chosen * (p - 1));
		if (column > row) return 0;
		const U small = row ? table[offset(p - column) + p - row] : 1;
		const U value = small * binomial.comb(groups, chosen) % p;
		const bool negative = (groups - chosen + row - column) % 2 != 0;
		return int(value && (negative ^ (!signed_values && (n - k) % 2)) ? p - value : value);
	}
	[[nodiscard]] int second(I n, I k) const {
		if (k < 0 || k > n) return 0;
		if (n == k) return 1;
		if (!k) return 0;
		const I groups = k / p;
		const U column = U(k % p);
		const I exponent = (n - groups - 1) / (p - 1);
		const U row = U(n - groups - exponent * (p - 1));
		if (!column) return row == p - 1 ? int(binomial.comb(exponent, groups - 1)) : 0;
		if (column > row) return 0;
		return int(table[offset(row) + column] * binomial.comb(exponent, groups) % p);
	}
};

#endif
