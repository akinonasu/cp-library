#include "math/single_bell.hpp"
#include "math/single_integer_power.hpp"
#include "math/single_montmort.hpp"
#include "math/single_partition.hpp"
#include "math/single_stirling_first.hpp"
#include "math/single_stirling_second.hpp"
#include "math/single_subset_sum_count.hpp"
#include "math/bell_number.hpp"
#include "math/montmort_number.hpp"
#include "math/stirling_number_second.hpp"
#include "math/partition_number.hpp"
#include <cassert>
#include <climits>
#include <random>

static void check_numbers() {
	const auto bell = bell_number(100000);
	const auto part = partition_number(100000);
	for (int n = 0; n <= 256; ++n) {
		assert(single_bell(n) == bell[n]);
		assert(single_partition(n) == part[n]);
		auto a = integer_power_table(n, n);
		assert(single_integer_power(n, n) == a[n]);
	}
	for (int n : {1023, 1024, 1025, 65535, 65536, 99999, 100000}) {
		assert(single_bell(n) == bell[n]);
		assert(single_partition(n) == part[n]);
	}
	assert(single_integer_power(-3, 3) == -27);
	assert(single_integer_power(-1, LLONG_MAX) == -1);
}

static void check_montmort() {
	auto values = montmort_number(1000000);
	for (int n : {0, 1, 2, 5, 100, 16383, 16384, 16385, 65535, 65536, 65537, 123456, 999999, 1000000}) {
		assert(single_montmort(n) == values[n]);
		assert(single_montmort(n, mint::mod()) == int(values[n].val()));
		assert(single_montmort(n + mint::mod()) == -values[n]);
	}
	for (int mod : {1, 2, 3, 4, 7, 12, 57, 1000, INT_MAX}) {
		auto a = montmort_number(1024, mod);
		for (int i = 0; i <= 1024; ++i) assert(single_montmort(i, mod) == a[i]);
	}
	for (long long n : {998244352LL, 1000000000000000000LL, LLONG_MAX}) {
		assert(single_montmort(n) == n * single_montmort(n - 1) + (n % 2 ? -1 : 1));
	}
}

static void check_stirling() {
	for (int n = 0; n <= 96; ++n) {
		const auto a = stirling_number_first(n), b = stirling_number_second(n);
		for (int k = 0; k <= n + 1; ++k) {
			mint x = k <= n ? a[k] : mint(0);
			assert(single_stirling_first(n, k) == x);
			assert(single_stirling_first(n, k, false) == ((n - k) % 2 ? -x : x));
			assert(single_stirling_second(n, k) == (k <= n ? b[k] : mint(0)));
		}
	}
	for (int n : {1023, 1024, 4097, 10000}) {
		const auto a = stirling_number_first(n), b = stirling_number_second(n);
		for (int k : {1, 8, 9, n / 2, n - n / 8 - 1, n - n / 8, n - n / 17, n - n / 17 - 1, n - 2}) {
			assert(single_stirling_first(n, k) == a[k]);
			assert(single_stirling_second(n, k) == b[k]);
		}
	}
	for (int n : {1 << 22, int(mint::mod()), INT_MAX}) {
		const mint c = mint(n) * (n - 1) * (n - 2) / 24;
		assert(single_stirling_first(n, n - 2) == c * (3LL * n - 1));
		if (unsigned(n - 2) < mint::mod()) assert(single_stirling_second(n, n - 2) == c * (3LL * n - 5));
	}
	for (long long n : {998244352LL, 998244353LL, LLONG_MAX}) {
		assert(single_stirling_second(n, 2) == mint(2).pow(n - 1) - 1);
		assert(single_stirling_second(n, 9) == 9 * single_stirling_second(n - 1, 9) + single_stirling_second(n - 1, 8));
	}
}

static void check_subsets() {
	assert(single_subset_sum_count({}, 0) == 1);
	assert(single_subset_sum_count({0, 0, 0}, 0) == 8);
	assert(single_subset_sum_count({INT_MAX, INT_MAX, 0}, INT_MAX) == 4);
	std::mt19937 gen(17);
	for (int i = 0; i < 50; ++i) {
		std::vector<int> a(i % 17);
		int sum = 0;
		for (int &x : a) sum += x = int(gen() % 8) * (i % 3 + 1);
		const auto expected = subset_sum_count(a, sum);
		assert(single_subset_sum_count(a, -1) == 0 && single_subset_sum_count(a, sum + 1) == 0);
		for (int j = 0; j <= sum; ++j) assert(single_subset_sum_count(a, j) == expected[j]);
	}
}

int main() {
	check_numbers();
	check_montmort();
	check_stirling();
	check_subsets();
}
