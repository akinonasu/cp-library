#ifndef CP_PRIME_BINOMIAL_TABLE_HPP
#define CP_PRIME_BINOMIAL_TABLE_HPP

#include "barrett32.hpp"
#include <algorithm>
#include "assert.hpp"
#include <cstdint>
#include <vector>

namespace prime_binomial_detail {
class Table {
	using U = std::uint32_t;
	using W = std::uint64_t;
	Barrett32 ring;
	std::vector<U> fact, finv;

	U digit(U n, U k) const {
		return ring.mul(fact[n], ring.mul(finv[k], finv[n - k]));
	}
public:
	Table(U prime, W max_n)
		: ring(prime), fact(std::min<W>(max_n, prime - 1) + 1), finv(fact.size()) {
		assert(prime >= 2);
		const U last = U(fact.size() - 1);
		fact[0] = 1;
		for (U i = 1; i <= last; ++i) fact[i] = ring.mul(fact[i - 1], i);
		finv[last] = last == prime - 1 ? prime - 1 : ring.pow(fact[last], prime - 2);
		for (U i = last; i; --i) finv[i - 1] = ring.mul(finv[i], i);
	}
	[[nodiscard]] U comb(W n, W k) const {
		const U p = ring.mod;
		assert(n < fact.size() || fact.size() == p);
		if (k > n) return 0;
		if (n < p) return digit(U(n), U(k));
		if (p == 2) return (n & k) == k;
		U value = 1;
		while (k) {
			const U a = U(n % p), b = U(k % p);
			if (a < b) return 0;
			value = ring.mul(value, digit(a, b));
			n /= p;
			k /= p;
		}
		return value;
	}
};
}

#endif
