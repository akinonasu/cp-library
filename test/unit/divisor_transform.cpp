#include "math/divisor_transform.hpp"
#include <algorithm>
#include <cassert>
#include <random>

void check_fixed_divisors(const DivisorTransform &transform, std::uint64_t n, std::mt19937 &rng) {
	const auto &ds = transform.divisors();
	auto sorted = ds;
	std::sort(sorted.begin(), sorted.end());
	assert(sorted == divisors(n));
	std::vector<long long> values(ds.size());
	for (auto &x : values) x = static_cast<int>(rng() % 201) - 100;
	std::vector<long long> sums(ds.size());
	for (std::size_t i = 0; i < ds.size(); ++i)
		for (std::size_t j = 0; j < ds.size(); ++j)
			if (ds[i] % ds[j] == 0) sums[i] += values[j];
	auto transformed = values;
	transform.zeta_transform(transformed);
	assert(transformed == sums);
	transform.mobius_transform(sums);
	assert(sums == values);
}

int main() {
	std::mt19937 rng(20261209);
	for (int n = 0; n <= 130; ++n) {
		std::vector<long long> a(n);
		for (auto &x : a) x = static_cast<int>(rng() % 201) - 100;
		auto divisor_sums = a, multiple_sums = a;
		for (int i = 1; i < n; ++i)
			for (int j = 1; j < n; ++j) {
				if (i != j && i % j == 0) divisor_sums[i] += a[j];
				if (i != j && j % i == 0) multiple_sums[i] += a[j];
			}

		auto divisors = a, multiples = a;
		divisor_zeta_transform(divisors);
		multiple_zeta_transform(multiples);
		assert(divisors == divisor_sums && multiples == multiple_sums);
		divisor_mobius_transform(divisors);
		multiple_mobius_transform(multiples);
		assert(divisors == a && multiples == a);

		const auto primes = prime_sieve(a.size());
		divisor_zeta_transform(divisors, primes);
		multiple_zeta_transform(multiples, primes);
		assert(divisors == divisor_sums && multiples == multiple_sums);
		divisor_mobius_transform(divisors, primes);
		multiple_mobius_transform(multiples, primes);
		assert(divisors == a && multiples == a);
	}
	for (std::uint64_t n = 1; n <= 400; ++n) check_fixed_divisors(DivisorTransform(n), n, rng);
	for (std::uint64_t n : {735134400ULL, 1000000000ULL, 18446744073709551615ULL}) {
		auto factors = factorize_count(n);
		std::reverse(factors.begin(), factors.end());
		check_fixed_divisors(DivisorTransform(factors), n, rng);
	}
}
