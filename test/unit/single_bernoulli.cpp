#include "math/single_bernoulli.hpp"
#include "math/bernoulli_number.hpp"
#include <cassert>

int main() {
	assert(single_bernoulli(0) == 1);
	assert(2 * single_bernoulli(1) == -1);
	assert(6 * single_bernoulli(2) == 1);
	assert(30 * single_bernoulli(4) == -1);
	assert(2730 * single_bernoulli(12) == -691);
	assert(single_bernoulli(mint::mod() - 2) == 0);

	const auto expected = bernoulli_number(500000);
	for (int i = 0; i <= 1024; ++i) assert(single_bernoulli(i) == expected[i]);
	for (int m = 729; m <= 250000; m *= 3)
		for (int i = 2 * m - 4; i <= 2 * m; i += 2) assert(single_bernoulli(i) == expected[i]);
	for (int i : {4092, 4094, 4096, 4098, 12346, 65536, 100000, 499998, 500000})
		assert(single_bernoulli(i) == expected[i]);
}
