#include "math/catalan_number.hpp"
#include "math/modint.hpp"
#include <cassert>
#include <vector>

int main() {
	const auto all = catalan_numbers(150);
	assert(all.size() == 151);
	assert(catalan_numbers(0) == std::vector<mint>{1});
	for (int k = 1; k <= 8; ++k) {
		std::vector<mint> f(151), power(151);
		f[0] = 1;
		for (int n = 1; n <= 150; ++n) {
			power = f;
			for (int e = 1; e < k; ++e) {
				for (int d = n - 1; d > 0; --d)
					for (int j = 1; j <= d; ++j) power[d] += power[d - j] * f[j];
			}
			f[n] = power[n - 1];
			assert(catalan_number(n, k) == f[n]);
			if (k == 2) assert(f[n] == all[n]);
		}
	}
	assert(catalan_number(0) == 1);
	assert(catalan_number<StaticModint<7>>(6).val() == 6);
	assert(catalan_number<StaticModint<7>>(2, 2000000000).val() == 2000000000 % 7);
	assert(catalan_numbers<StaticModint<7>>(5)[4].val() == 0);
}
