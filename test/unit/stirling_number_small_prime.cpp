#include "math/stirling_number_small_prime.hpp"
#include <cassert>
#include <random>

int main() {
	std::mt19937_64 rng(973);
	for (int p : {2, 3, 5, 7, 13, 31, 97, 257, 4999}) {
		StirlingNumberSmallPrime s(p);
		assert(s.mod() == p);
		assert(!s.first(0, -1) && !s.first(-1, 0) && !s.second(0, -1) && !s.second(-1, 0));
		constexpr int size = 640;
		std::vector<int> a(size + 1), b(size + 1);
		a[0] = b[0] = 1;
		for (int n = 0; n <= size; ++n) {
			for (int k = n; k >= 1; --k) {
				a[k] = (a[k - 1] + (n - 1) * a[k]) % p;
				b[k] = (b[k - 1] + k * b[k]) % p;
			}
			a[0] = b[0] = n == 0;
			for (int k = 0; k <= n; ++k) {
				assert(s.first(n, k, false) == a[k]);
				assert(s.first(n, k) == ((n - k) % 2 ? (p - a[k]) % p : a[k]));
				assert(s.second(n, k) == b[k]);
			}
			assert(!s.first(n, n + 1) && !s.second(n, n + 1));
		}
		for (int t = 0; t < 10000; ++t) {
			const std::int64_t n = t < 3 ? INT64_MAX : std::int64_t(rng() & INT64_MAX);
			const std::int64_t k = t % 3 == 0 ? rng() % n : t % 3 == 1 ? n - rng() % p : rng() % p;
			assert(s.first(n, k) == (s.first(n - 1, k - 1) + (p - (n - 1) % p) * s.first(n - 1, k)) % p);
			assert(s.second(n, k) == (s.second(n - 1, k - 1) + k % p * s.second(n - 1, k)) % p);
		}
	}
}
