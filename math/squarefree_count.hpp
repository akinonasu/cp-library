#ifndef SQUAREFREE_COUNT_HPP
#define SQUAREFREE_COUNT_HPP

#include "kth_root.hpp"
#include "prime_sieve.hpp"
#include <array>
#include <bit>
#include <cmath>
#include <cstdint>
#include <vector>

namespace squarefree_count_detail {
using U = std::uint32_t;
using L = std::uint64_t;

inline U root(L n) { return U(kth_root(n, 2)); }

inline constexpr U wheel = 2310, period = 210 * 210;

template <U length, U... divisors>
inline auto counts() {
	std::array<std::uint16_t, length + 1> a{};
	for (U i = 1; i <= length; ++i) a[i] = a[i - 1] + ((i % divisors != 0) && ...);
	return a;
}

inline U rank(U x) {
	static const auto prefix = counts<wheel, 2, 3, 5, 7, 11>();
	return x / wheel * 480 + prefix[x % wheel];
}

inline L count7(L x) {
	static const auto prefix = counts<period, 4, 9, 25, 49>();
	return x / period * 27648 + prefix[x % period];
}

inline L count11(L x) {
	return count7(x) - count7(x / 121);
}

struct Factor {
	U d;
	int mu;
	L inverse;
};

struct Prime {
	L inverse;
	U p, shift;
	U divide_square(L a) const {
		return U(L((__uint128_t(a) * inverse) >> 64) >> shift);
	}
};

inline void enumerate(L n, U c, U m, std::vector<int>& low, std::vector<int>& high) {
	std::vector<Prime> primes;
	primes.reserve(std::size_t(double(c) / (std::log(double(c)) - 1.1)));
	for_each_prime(c + 1, [&](std::size_t p) {
		if (p <= 11) return;
		const L square = L(p) * p;
		const U shift = U(std::bit_width(square) - 1);
		primes.push_back({L((__uint128_t(1) << (64 + shift)) / square) + 1, U(p), shift});
	});
	primes.push_back({0, UINT32_MAX, 0});
	auto add = [&](U x, int weight) {
		if (x <= c) low[rank(x)] += weight;
		else high[n / (L(x) * x)] += weight;
	};
	auto dfs = [&](auto& self, U i, U x, int mu) -> void {
		const U top = m / x;
		for (; L(primes[i].p) * primes[i].p <= top; ++i) {
			const U p = primes[i].p, y = x * p;
			if (mu != 1) add(y, 1 - mu);
			self(self, i + 1, y, -mu);
			for (L z = y * p; z <= m; z *= p) {
				add(U(z), 1);
				self(self, i + 1, U(z), 0);
			}
		}
		if (mu == 1) return;
		for (; L(x) * primes[i].p <= c; ++i) low[rank(x * primes[i].p)] += 1 - mu;
		const L a = n / (L(x) * x);
		for (; primes[i].p <= top; ++i) high[primes[i].divide_square(a)] += 1 - mu;
	};
	low[1] = 2;
	dfs(dfs, 0, 1, 1);
}

inline L solve(L n) {
	const U end = root(root(n));
	const U c = std::max(end, U(std::pow(double(n), 0.4) * 0.12) + 1);
	const U m = 13 * c;
	const U b = U(n / (L(c + 1) * (c + 1)));
	const U k = U(n / (L(m + 1) * (m + 1)));
	std::vector<int> low(rank(c) + 1), high(b + 1);
	enumerate(n, c, m, low, high);

	std::vector<Factor> rough;
	std::vector<U> residues;
	for (U i = 1; i < wheel; i += 2)
		if (rank(i) != rank(i - 1)) residues.push_back(i);
	L answer = 0;
	U j = 0;
	for (U block = 0; block <= c; block += wheel) {
		for (U r : residues) {
			const U d = block + r;
			if (d > c) break;
			++j;
			const int mu = low[j] - 1;
			low[j] = low[j - 1] + mu;
			answer += mu * count11(n / (L(d) * d));
			if (d > 1 && d <= end) rough.push_back({d, mu, UINT64_MAX / d + 1});
		}
	}

	std::vector<unsigned char> good(b + 1, 1);
	for (U a : {4, 9, 25, 49, 121})
		for (U i = a; i <= b; i += a) good[i] = 0;
	int sum = low.back() + int(rank(c));
	for (U i = b; i > k; --i) {
		sum += high[i];
		if (good[i]) high[i] = sum - int(rank(root(n / i)));
	}
	for (U i = k; i; --i) {
		if (!good[i]) continue;
		const U x = root(n / i), s = rank(root(x));
		std::int64_t acc = 1 - std::int64_t(rank(x)) + std::int64_t(s) * low[s];
		for (U h = 0; h < s - 1; ++h) {
			const auto [d, mu, inverse] = rough[h];
			const U q = U((__uint128_t(x) * inverse) >> 64);
			const U t = rank(q);
			acc -= std::int64_t(mu) * t + (q > c ? high[i * d * d] : low[t]);
		}
		high[i] = int(acc);
	}
	for (U i = 1; i <= b; ++i) answer += (high[i] - low.back()) * good[i];
	return answer;
}
}

inline std::uint64_t squarefree_count(std::uint64_t n) {
	if (n >= 10000000) return squarefree_count_detail::solve(n);
	const auto r = squarefree_count_detail::root(n);
	std::vector<signed char> mu(r + 1, 1);
	for_each_prime(r + 1, [&](unsigned p) {
		for (unsigned j = p; j <= r; j += p) mu[j] *= -1;
		for (unsigned j = p * p; j <= r; j += p * p) mu[j] = 0;
	});
	std::uint64_t ans = 0;
	for (unsigned i = 1; i <= r; ++i) ans += mu[i] * (n / (i * i));
	return ans;
}

#endif
