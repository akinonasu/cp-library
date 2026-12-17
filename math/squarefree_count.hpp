#ifndef SQUAREFREE_COUNT_HPP
#define SQUAREFREE_COUNT_HPP

#include "kth_root.hpp"
#include "prime_sieve.hpp"
#include <algorithm>
#include <array>
#include <bit>
#include <cmath>
#include <cstdint>
#include <utility>
#include <vector>

namespace squarefree_count_detail {
using U = std::uint32_t;
using L = std::uint64_t;

inline U root(L n) { return U(kth_root(n, 2)); }

inline constexpr U wheel = 2310, period = 210 * 210;

template <U length, U... divisors>
inline constexpr auto counts() {
	struct Table { std::uint16_t prefix[length + 1]; };
	Table a{};
	for (U i = 1; i <= length; ++i) a.prefix[i] = a.prefix[i - 1] + ((i % divisors != 0) && ...);
	return a;
}

inline constexpr auto rough_table = counts<wheel, 2, 3, 5, 7, 11>();
inline constexpr auto free_table = counts<period, 4, 9, 25, 49>();

inline constexpr U rank(U x) {
	return x / wheel * 480 + rough_table.prefix[x % wheel];
}

template <class T>
inline T count7(T x) {
	return x / period * 27648 + free_table.prefix[x % period];
}

template <class T>
inline T count11(T x) {
	return count7(x) - count7(x / 121);
}

struct Factor {
	U d;
	int mu;
	L inverse;

	U quotient_rank(U x) const {
		const __uint128_t q = __uint128_t(x) * inverse;
		return U(q >> 64) * 480 + rough_table.prefix[U((__uint128_t(L(q)) * wheel) >> 64)];
	}
};

inline void enumerate(L n, U c, U m, std::vector<int>& low, std::vector<int>& high) {
	std::vector<U> primes;
	std::vector<L> quotients;
	primes.reserve(std::size_t(double(c) / (std::log(double(c)) - 1.25)) + 16);
	quotients.reserve(primes.capacity());
	for_each_prime(c + 1, [&](std::size_t p) {
		if (p <= 11) return;
		primes.push_back(U(p));
		quotients.push_back(n / (L(p) * p));
	});
	primes.push_back(UINT32_MAX);
	auto add = [&](U x, int weight) {
		if (x <= c) low[rank(x)] += weight;
		else high[n / (L(x) * x)] += weight;
	};
	auto dfs = [&](auto& self, U i, U x, int mu) -> void {
		const U top = m / x;
		for (; L(primes[i]) * primes[i] <= top; ++i) {
			const U p = primes[i], y = x * p;
			if (mu != 1) add(y, 1 - mu);
			self(self, i + 1, y, -mu);
			for (L z = y * p; z <= m; z *= p) {
				add(U(z), 1);
				self(self, i + 1, U(z), 0);
			}
		}
		if (mu == 1) return;
		for (; L(x) * primes[i] <= c; ++i) low[rank(x * primes[i])] += 1 - mu;
		if (primes[i] > top) return;
		const L square = L(x) * x;
		const U shift = U(std::bit_width(square) - 1);
		const L inverse = L((__uint128_t(1) << (64 + shift)) / square) + 1;
		do {
			const L q = L((__uint128_t(quotients[i]) * inverse) >> 64);
			high[q >> shift] += 1 - mu;
		} while (primes[++i] <= top);
	};
	low[1] = 2;
	dfs(dfs, 0, 1, 1);
}

inline L solve(L n) {
	const U end = root(root(n));
	const U m = U(std::pow(double(n), 0.4) * 1.35);
	const U c = std::max(m / 12 + 1, U(std::cbrt(double(n)) * 1.8));
	const U b = U(n / (L(c + 1) * (c + 1)));
	const U k = U(n / (L(m + 1) * (m + 1)));
	std::vector<int> low(rank(c) + 1), high(b + 1);
	enumerate(n, c, m, low, high);

	std::vector<Factor> rough;
	rough.reserve(rank(end));
	static constexpr auto residues = [] {
		std::array<U, 480> values{};
		U j = 0;
		for (U i = 1; i < wheel; i += 2)
			if (rank(i) != rank(i - 1)) values[j++] = i;
		return values;
	}();
	L answer = 0;
	U j = 0;
	for (U block = 0; block <= c; block += wheel) {
		for (U r : residues) {
			const U d = block + r;
			if (d > c) break;
			++j;
			const int mu = low[j] - 1;
			low[j] = low[j - 1] + mu;
			const L q = n / (L(d) * d);
			answer += mu * (d > end ? count11(U(q)) : count11(q));
			if (d > 1 && d <= end) rough.push_back({d, mu, UINT64_MAX / (d * wheel) + 1});
		}
	}

	std::vector<unsigned char> good(b + 1, 1);
	for (U a : {4, 9, 25, 49, 121})
		for (U i = a; i <= b; i += a) good[i] = 0;
	int sum = low.back() + int(rank(c));
	for (U i = b; i > k; --i) {
		sum += high[i];
		if (good[i]) {
			high[i] = sum - int(rank(root(n / i)));
			answer += high[i] - low.back();
		}
	}
	for (U i = k; i; --i) {
		if (!good[i]) continue;
		const U x = root(n / i), s = rank(root(x));
		U acc = 1 - rank(x) + s * low[s];
		const U mid = rank(x / (c + 1));
		U h = 0;
		for (; h + 1 < mid; ++h) {
			const auto& f = rough[h];
			acc -= U(f.mu) * f.quotient_rank(x) + high[i * f.d * f.d];
		}
		for (; h + 1 < s; ++h) {
			const auto& f = rough[h];
			const U t = f.quotient_rank(x);
			acc -= U(f.mu) * t + low[t];
		}
		high[i] = int(acc);
		answer += high[i] - low.back();
	}
	return answer;
}

inline L small_count(U n) {
	if (n < 169) return count11(n);
	static constexpr auto small = [] {
		signed char mu[3163]{};
		mu[1] = 1;
		for (U i = 1; i < 3163; ++i)
			for (U j = i + i; j < 3163; j += i) mu[j] -= mu[i];
		std::array<std::pair<U, int>, rank(3162)> terms{};
		U j = 0;
		for (U i = 1; i < 3163; i += 2)
			if (i % 3 && i % 5 && i % 7 && i % 11) terms[j++] = {i * i, mu[i]};
		return terms;
	}();
	L ans = 0;
	for (auto [square, mu] : small) {
		if (square > n) break;
		ans += L(mu) * count11(n / square);
	}
	return ans;
}
}

inline std::uint64_t squarefree_count(std::uint64_t n) {
	if (n < 10000000) return squarefree_count_detail::small_count(std::uint32_t(n));
	return squarefree_count_detail::solve(n);
}

#endif
