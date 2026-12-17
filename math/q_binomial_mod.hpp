#ifndef CP_MATH_Q_BINOMIAL_MOD_HPP
#define CP_MATH_Q_BINOMIAL_MOD_HPP

#include "../components/prime_binomial_table.hpp"
#include <algorithm>
#include <cstdint>
#include <optional>
#include <stdexcept>
#include <vector>

class QBinomialMod {
	using U = std::uint32_t;
	using I = std::int64_t;
	Barrett32 ring;
	I limit;
	U order = 0;
	std::vector<U> fact, finv;
	std::optional<prime_binomial_detail::Table> ordinary;

	static U checked(U prime, U q, I max_n) {
		if (prime < 2 || q >= prime || max_n < 0) throw std::invalid_argument("QBinomialMod parameters");
		return prime;
	}
	U digit(U n, U k) const {
		return ring.mul(fact[n], ring.mul(finv[k], finv[n - k]));
	}
public:
	QBinomialMod(U prime, U q, I max_n) : ring(checked(prime, q, max_n)), limit(max_n) {
		if (!q) return;
		if (q == 1) order = 1;
		else {
			const U end = U(std::min<I>(max_n, prime - 1));
			fact.push_back(1);
			U power = 1, product = 1;
			for (U i = 1; i <= end; ++i) {
				const U next = ring.mul(power, q);
				if (next == 1) {
					order = i;
					break;
				}
				power = next;
				product = ring.mul(product, power - 1);
				fact.push_back(product);
			}
			finv.resize(fact.size());
			const U step = ring.pow(q, prime - 2);
			finv.back() = product = ring.pow(product, prime - 2);
			for (U i = U(fact.size() - 1); i; --i) {
				product = ring.mul(product, power - 1);
				power = ring.mul(power, step);
				finv[i - 1] = product;
			}
		}
		if (order) ordinary.emplace(prime, max_n / order);
	}
	[[nodiscard]] U mod() const { return ring.mod; }
	[[nodiscard]] I max_n() const { return limit; }
	[[nodiscard]] U comb(I n, I k) const {
		if (k < 0 || k > n) return 0;
		if (n > limit) throw std::out_of_range("QBinomialMod n");
		if (!order) return fact.empty() ? 1 : digit(U(n), U(k));
		if (order == 1) return ordinary->comb(n, k);
		const U a = U(n % order), b = U(k % order);
		if (a < b) return 0;
		return ring.mul(digit(a, b), ordinary->comb(n / order, k / order));
	}
	[[nodiscard]] U operator()(I n, I k) const { return comb(n, k); }
};

#endif
