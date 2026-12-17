#include "math/two_square_sum.hpp"
#include <algorithm>
#include <cassert>
#include <cstdint>
#include <limits>
#include <utility>
#include <vector>

using U = std::uint64_t;
using Pair = std::pair<U, U>;

void check(U n, std::size_t count) {
	auto result = two_square_sum(n);
	assert(result.size() == count);
	std::sort(result.begin(), result.end());
	assert(std::adjacent_find(result.begin(), result.end()) == result.end());
	for (auto [x, y] : result) {
		assert(__uint128_t(x) * x + __uint128_t(y) * y == n);
		assert(std::binary_search(result.begin(), result.end(), Pair{y, x}));
	}
}

int main() {
	constexpr U limit = 20000;
	std::vector<std::vector<Pair>> expected(limit + 1);
	for (U x = 0; x * x <= limit; ++x)
		for (U y = 0; x * x + y * y <= limit; ++y) expected[x * x + y * y].emplace_back(x, y);
	for (U n = 0; n <= limit; ++n) {
		auto actual = two_square_sum(n);
		std::sort(actual.begin(), actual.end());
		assert(actual == expected[n]);
	}
	check(U(1) << 63, 1);
	check(U(1) << 62, 2);
	check(18446744073709551557ULL, 2);
	check(std::numeric_limits<U>::max(), 0);
	constexpr U m = (U(1) << 32) - 1;
	check(m * m, 82);
	U p = 1;
	for (int i = 1; i <= 27; ++i) {
		p *= 5;
		check(p, i + 1 + (i % 2 == 0));
		check(2 * p, i + 1);
	}
}
