#include "math/primitive_root.hpp"
#include <cassert>
#include <cstdint>

int main() {
	using U = std::uint64_t;
	for (U p = 2; p < 3000; ++p) {
		bool prime = true;
		for (U d = 2; d * d <= p; ++d) if (p % d == 0) prime = false;
		if (!prime) continue;
		const auto g = primitive_root(p);
		assert(1 <= g && g < p);
		for (U a = 1; a <= g; ++a) {
			U x = a, order = 1;
			while (x != 1) x = x * a % p, ++order;
			assert((order == p - 1) == (g == a));
		}
	}
	assert(primitive_root(65537) == 3);
	assert(primitive_root(998244353) == 3);
	assert(primitive_root(18446744073709551557ULL) == 2);
}
