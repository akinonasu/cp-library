#include "math/squarefree_count.hpp"
#include <cassert>
#include <cstdint>
#include <random>
#include <vector>

int main() {
	constexpr unsigned limit = 100000;
	std::vector<bool> ok(limit + 1, true);
	for (unsigned i = 2; i * i <= limit; ++i)
		for (unsigned j = i * i; j <= limit; j += i * i) ok[j] = false;
	std::uint64_t total = 0;
	assert(squarefree_count(0) == 0);
	for (unsigned i = 1; i <= limit; ++i) {
		total += ok[i];
		assert(squarefree_count(i) == total);
	}

	std::vector<int> mu(1000001);
	mu[1] = 1;
	for (unsigned d = 1; d < mu.size(); ++d)
		for (unsigned j = 2 * d; j < mu.size(); j += d) mu[j] -= mu[d];
	auto check = [&](std::uint64_t n) {
		std::int64_t count = 0;
		for (std::int64_t i = 1; i * i <= std::int64_t(n); ++i)
			count += mu[i] * (std::int64_t(n) / (i * i));
		assert(squarefree_count(n) == std::uint64_t(count));
	};
	for (std::uint64_t i = 9999990; i <= 10000010; ++i) check(i);
	std::mt19937_64 rng(82714);
	for (unsigned i = 0; i < 200; ++i) check(rng() % 1000000000);
	for (unsigned i = 0; i < 24; ++i) check(rng() % 1000000000000ULL);
	for (std::uint64_t d : {3163, 13013, 30030, 65521, 1000000})
		for (auto n : {d * d - 1, d * d, d * d + 1}) check(n);

	assert(squarefree_count(1000000000000000000ULL) == 607927101854022750ULL);
	assert(squarefree_count(1000000014000000049ULL) == 607927110365002368ULL);
	assert(squarefree_count(18446744065119617025ULL) == 11214275658151146401ULL);
	assert(squarefree_count(UINT64_MAX) == 11214275663373200251ULL);
}
