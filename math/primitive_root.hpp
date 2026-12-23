#ifndef CP_LIBRARY_PRIMITIVE_ROOT_HPP
#define CP_LIBRARY_PRIMITIVE_ROOT_HPP

#include "factorize.hpp"
#include <algorithm>
#include <bit>
#include "../components/assert.hpp"
#include <cstdint>

namespace primitive_root_detail {
using U = std::uint64_t;

inline bool non_residue(U a, U p) {
	bool negative = false;
	while (a) {
		int shift = std::countr_zero(a);
		a >>= shift;
		negative ^= (shift & 1) && ((p & 7) == 3 || (p & 7) == 5);
		if (a == 1) break;
		negative ^= (a & p & 2) != 0;
		U r = p % a;
		p = a;
		a = r;
	}
	return negative;
}

inline bool check(const Montgomery64& m, U x, const U* first, int count) {
	if (x == m.one) return false;
	if (count <= 1) return true;
	int mid = count / 2;
	U left = 1, right = 1;
	for (int i = 0; i < mid; ++i) left *= first[i];
	for (int i = mid; i < count; ++i) right *= first[i];
	return check(m, m.pow(x, right), first, mid) && check(m, m.pow(x, left), first + mid, count - mid);
}
}

inline std::uint64_t primitive_root(std::uint64_t p) {
	assert(p >= 2);
	if (p == 2) return 1;
	auto primes = factorize((p - 1) >> std::countr_zero(p - 1));
	primes.erase(std::unique(primes.begin(), primes.end()), primes.end());
	std::uint64_t exponent = p - 1;
	for (auto q : primes) exponent /= q;
	Montgomery64 m(p);
	for (std::uint64_t g = 2; ; ++g) {
		if (!primitive_root_detail::non_residue(g, p)) continue;
		if (primes.empty() || primitive_root_detail::check(m, m.pow(m.in(g), exponent), primes.data(), int(primes.size())))
			return g;
	}
}

#endif
