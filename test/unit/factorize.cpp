#include "math/factorize.hpp"
#include <algorithm>
#include <cassert>
#include <cstdint>
#include <random>
#include <utility>
#include <vector>

using namespace std;

using U = uint64_t;
using W = __uint128_t;

void check(U n) {
	auto f = factorize(n);
	assert(is_sorted(f.begin(), f.end()));
	W product = 1;
	for (U p : f) {
		assert(is_prime(p));
		product *= p;
	}
	assert(product == n);
	auto counts = factorize_count(n);
	vector<U> expanded;
	for (auto [p, k] : counts) {
		assert(k > 0);
		for (int repeat_index = 0; repeat_index < k; ++repeat_index) expanded.push_back(p);
	}
	assert(expanded == f);
}

int main() {
	const int limit = 100000;
	vector<int> smallest(limit + 1);
	for (int i = 2; i < (limit + 1); ++i) {
		if (smallest[i]) continue;
		for (int j = i; j <= limit; j += i)
			if (!smallest[j]) smallest[j] = i;
	}
	for (int n = 0; n < (limit + 1); ++n) assert(is_prime(n) == (n >= 2 && smallest[n] == n));
	for (int n = 1; n < (limit + 1); ++n) {
		vector<U> expected;
		for (int x = n; x > 1; x /= smallest[x]) expected.push_back(smallest[x]);
		assert(factorize(n) == expected);
	}
	for (U n : {341ULL, 561ULL, 1105ULL, 1729ULL, 2047ULL, 1373653ULL, 25326001ULL,
				3215031751ULL, 2152302898747ULL, 3474749660383ULL, 341550071728321ULL,
				3825123056546413051ULL, 18446744073709551615ULL}) {
		assert(!is_prime(n));
		check(n);
	}
	for (U p : {2ULL, 3ULL, 41ULL, 65537ULL, 1000000007ULL, 4294967291ULL,
				9223372036854775783ULL, 18446744073709551557ULL}) {
		assert(is_prime(p));
		check(p);
	}
	for (U n : {1ULL, 1ULL << 63, 12157665459056928801ULL, 7450580596923828125ULL,
				1000000014000000049ULL, 18446744030759878681ULL,
				18446743979220271189ULL, 9223372036854775807ULL}) check(n);
	for (int bit : {50, 54, 60, 61}) for (U p : {41ULL, 43ULL, 65537ULL, 1000000007ULL, 1073741789ULL, 2147483647ULL}) {
		U lower = ((U(1) << bit) / p) | 1;
		while (!is_prime(lower)) lower -= 2;
		U upper = (((U(1) << bit) / p) + 1) | 1;
		while (!is_prime(upper)) upper += 2;
		for (U q : {lower, upper}) {
			check(p * q);
			assert((factorize(p * q) == vector<U>{min(p, q), max(p, q)}));
		}
	}
	{
		using F = factorize_detail::Factorizer;
		Montgomery64 carmichael(550177ULL * 1100353 * 1650529);
		U d = F::root_factor(carmichael);
		assert(d > 1 && d < carmichael.mod && carmichael.mod % d == 0);
		Montgomery64 smooth(602183201ULL * 906611119);
		assert(F::smooth_factor(F::RhoArithmetic(smooth)) == 602183201);
		Montgomery64 semiprime(519997903ULL * 631502941);
		d = F::elliptic_factor(F::RhoArithmetic(semiprime));
		assert(d == 519997903 || d == 631502941);
	}
	for (U p : {65537ULL, 1000003ULL, 1000033ULL}) check(p * p * p);
	mt19937_64 random(123);
	for (int repeat_index = 0; repeat_index < 10000; ++repeat_index) {
		U n = random() | 1;
		if (n == 1) n = 3;
		Montgomery64 m(n);
		U a = random() % n, b = random() % n;
		assert(m.reduce(m.in(a)) == a);
		assert(m.reduce(m.mul(m.in(a), m.in(b))) == W(a) * b % n);
		assert(m.reduce(m.add(m.in(a), m.in(b))) == (W(a) + b) % n);
	}
	for (U n : {(U(1) << 32) + 1, (U(1) << 40) - 1, (U(1) << 61) - 3, (U(1) << 61) - 1}) {
		Montgomery64 m(n);
		factorize_detail::Factorizer::RhoArithmetic arithmetic(m);
		U radix = (W(1) << 64) % n;
		for (int i = 0; i < 64; ++i) {
			U a = i < 2 ? 2 * n - 1 : random() % (2 * n);
			U b = i < 2 ? (i ? 4 * n - 1 : 0) : random() % (4 * n);
			U product = arithmetic.mul(a, b);
			assert(product < 2 * n && W(product) * radix % n == W(a) * b % n);
			for (U c : {1ULL, 32ULL}) {
				U next = arithmetic.step(a, c);
				assert(next < 2 * n && W(next) * radix % n == (W(a) * a + W(c) * radix) % n);
			}
		}
	}
	for (int repeat_index = 0; repeat_index < 1000; ++repeat_index) check(random() % 1000000000000ULL + 1);
	auto semiprimes = [&](int count, U first, U width) {
		for (int i = 0; i < count; ++i) {
			U p = (random() % width + first) | 1;
			U q = (random() % width + first) | 1;
			while (!is_prime(p)) p += 2;
			while (!is_prime(q)) q += 2;
			check(p * q);
			assert((factorize(p * q) == vector<U>{min(p, q), max(p, q)}));
		}
	};
	semiprimes(512, 150000000, 900000000);
	semiprimes(50, 3000000000, 1000000000);
	assert((factorize(18446743979220271189ULL) == vector<U>{4294967279ULL, 4294967291ULL}));
	assert((factorize_count(360) == vector<pair<U, int>>{{2, 3}, {3, 2}, {5, 1}}));
}
