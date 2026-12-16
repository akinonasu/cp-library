#include "math/q_binomial_mod.hpp"
#include <cassert>
#include <random>

int main() {
	for (unsigned p : {2u, 3u, 5u, 7u, 11u, 17u, 97u, 257u, 998244353u, 4294967291u}) {
		for (unsigned t = 0; t < std::min(40u, p); ++t) {
			const unsigned q = t & 1 ? p - 1 - t / 2 : t / 2;
			constexpr int size = 160;
			QBinomialMod choose(p, q, size);
			assert(choose.mod() == p && choose.max_n() == size);
			assert(!choose(-1, 0) && !choose(0, -1));
			std::vector<unsigned> row(size + 1), power(size + 1, 1);
			row[0] = 1;
			for (int i = 1; i <= size; ++i) power[i] = std::uint64_t(power[i - 1]) * q % p;
			for (int n = 0; n <= size; ++n) {
				for (int k = n; k > 0; --k)
					row[k] = (row[k - 1] + std::uint64_t(power[k]) * row[k]) % p;
				for (int k = 0; k <= n; ++k) assert(choose.comb(n, k) == row[k]);
				assert(!choose(n, n + 1));
			}
		}
	}
	std::mt19937_64 rng(73128);
	for (unsigned p : {2u, 3u, 5u, 13u, 251u}) {
		for (unsigned q = 0; q < std::min(8u, p); ++q) {
			QBinomialMod choose(p, q, INT64_MAX);
			for (int t = 0; t < 200; ++t) {
				const std::int64_t n = t ? std::int64_t(rng() & INT64_MAX) : INT64_MAX;
				const std::int64_t k = rng() % n;
				const unsigned power = Barrett32(p).pow(q, k);
				assert(choose(n, k) == choose(n, n - k));
				assert(choose(n, k) == (choose(n - 1, k - 1) + power * choose(n - 1, k)) % p);
			}
		}
	}
	QBinomialMod choose(11, 2, 0);
	assert(choose(0, 0) == 1 && choose(1, -1) == 0);
	bool caught = false;
	try { (void)choose(1, 0); } catch (const std::out_of_range &) { caught = true; }
	assert(caught);
	caught = false;
	try { QBinomialMod invalid(2, 2, 0); } catch (const std::invalid_argument &) { caught = true; }
	assert(caught);
}
