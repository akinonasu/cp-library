#include "math/kth_root_mod.hpp"
#include <cassert>
#include <cstdint>
#include <limits>
#include <numeric>
#include <random>
#include <vector>

namespace {
using U = std::uint64_t;
U power(U x, U e, U p) {
	U r = 1;
	for (; e; e >>= 1) {
		if (e & 1) r = __uint128_t(r) * x % p;
		x = __uint128_t(x) * x % p;
	}
	return r;
}

void verify(U a, U k, U p, bool possible) {
	auto r = kth_root_mod(a, k, p);
	assert(r.has_value() == possible);
	if (r) assert(*r < p && power(*r, k, p) == a % p);
}

void small_primes() {
	for (U p = 2; p <= 200; ++p) {
		bool prime = true;
		for (U j = 2; j * j <= p; ++j)
			if (p % j == 0) prime = false;
		if (!prime) continue;
		for (U k = 0; k <= p + 1; ++k) {
			std::vector<bool> exists(p);
			for (U x = 0; x < p; ++x) exists[power(x, k, p)] = true;
			for (U a = 0; a < p; ++a) verify(a + p, k, p, exists[a]);
		}
	}
}

void large_primes() {
	constexpr U largest = std::numeric_limits<U>::max();
	constexpr U primes[] = {65537, 998244353, 4294967291, 15564440312192434177ULL, 16210220612075905069ULL,
		7748603820800781251ULL, 18446744069414584321ULL, 18446744073709551557ULL};
	std::mt19937_64 random(48);
	for (U p : primes) {
		const U exponents[] = {0, 1, 2, 3, 5, 6, 12, 36, 729, 1ULL << 31, p - 1, p, largest};
		for (U k : exponents) {
			verify(0, k, p, k > 0);
			verify(1, k, p, true);
			verify(largest, k, p, largest % p == 0 ? k > 0 : power(largest, (p - 1) / std::gcd(k, p - 1), p) == 1);
			for (int rep = 0; rep < 12; ++rep) verify(power(random(), k, p), k, p, true);
		}
		for (int rep = 0; rep < 500; ++rep) {
			U k = random(), a = random() % (p - 1) + 1;
			verify(a, k, p, power(a, (p - 1) / std::gcd(k, p - 1), p) == 1);
		}
	}
	for (auto [q, p] : std::vector<std::pair<U, U>>{
		{2147483423, 18446740208239187717ULL}, {2097047, 18443973443131845647ULL}, {6131, 17325531892674239303ULL}}) {
		for (U k : {q, q * q, q * 2})
			for (int rep = 0; rep < 4; ++rep) verify(power(random(), k, p), k, p, true);
	}
}
}

int main() {
	small_primes();
	large_primes();
}
