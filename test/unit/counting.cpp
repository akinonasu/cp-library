#include "math/bell_number.hpp"
#include "math/bernoulli_number.hpp"
#include "math/count_distinct_subsequences.hpp"
#include "math/integer_power_table.hpp"
#include "math/montmort_number.hpp"
#include "math/partition_number.hpp"
#include "math/stirling_number_first.hpp"
#include "math/stirling_number_second.hpp"
#include "math/subset_sum_count.hpp"
#include "math/sum_of_exponential_times_polynomial.hpp"
#include <algorithm>
#include <cassert>
#include <climits>
#include <cstdint>
#include <random>
#include <set>

using Row = std::vector<mint>;

static void bell_numbers() {
	Row stirling(4129), expected(4129);
	stirling[0] = expected[0] = 1;
	for (int i = 1; i < int(expected.size()); ++i) {
		for (int j = i; j > 0; --j) {
			stirling[j] = stirling[j - 1] + j * stirling[j];
			expected[i] += stirling[j];
		}
		stirling[0] = 0;
	}
	for (int m = 128; m <= 4096; m *= 2) {
		for (int start : {m, m + m / 4, m + m / 2, m + 3 * m / 4}) {
			for (int offset : {-2, -1, 0, 1, 6, 7, 8, 15, 16, 31, 32}) {
				const int n = start + offset;
				if (n >= int(expected.size())) continue;
				const auto actual = bell_number(n);
				assert(actual.size() == std::size_t(n + 1));
				assert(std::equal(actual.begin(), actual.end(), expected.begin()));
#if CP_GCC_LINUX64
				if (bell_number_detail::use_native(n)) {
					using namespace bell_number_detail;
					const auto size = actual.size();
					Arena arena(Arena::footprint(size) + scratch_words(size));
					const auto words = arena.take(size);
					compute<false>(arena, words.data(), size);
					for (int i = 0; i <= n; ++i) assert(words[i] == expected[i].val());
				}
#endif
			}
		}
	}
}

static void numbers() {
	const int n = 128;
	std::vector<Row> s(n + 1, Row(n + 1)), t = s;
	s[0][0] = t[0][0] = 1;
	auto bell = bell_number(n);
	auto bernoulli = bernoulli_number(n);
	assert(bernoulli[0] == 1 && bernoulli[1] * 2 == -1);
	Row choose{1};
	for (int i = 0; i <= n; ++i) {
		auto a = stirling_number_first(i);
		auto b = stirling_number_second(i);
		auto u = stirling_number_first(i, false);
		assert(int(a.size()) == i + 1 && b.size() == a.size() && u.size() == a.size());
		mint total = 0, sum = 0;
		choose.push_back(0);
		for (int j = i + 1; j; --j) choose[j] += choose[j - 1];
		for (int j = 0; j <= i; ++j) {
			if (j) {
				s[i][j] = s[i - 1][j - 1] - (i - 1) * s[i - 1][j];
				t[i][j] = t[i - 1][j - 1] + j * t[i - 1][j];
			}
			assert(a[j] == s[i][j] && b[j] == t[i][j]);
			assert(u[j] == ((i - j) % 2 ? -a[j] : a[j]));
			total += b[j];
			sum += choose[j] * bernoulli[j];
		}
		assert(total == bell[i] && sum == int(i == 0));
	}
	for (int k = 0; k <= n + 1; ++k) {
		auto a = stirling_number_first_fixed_k(n, k);
		auto b = stirling_number_second_fixed_k(n, k);
		auto u = stirling_number_first_fixed_k(n, k, false);
		assert(a.size() == n + 1 && b.size() == a.size() && u.size() == a.size());
		for (int i = 0; i <= n; ++i) {
			assert(a[i] == (i < k ? mint(0) : s[i][k]));
			assert(b[i] == (i < k ? mint(0) : t[i][k]));
			assert(u[i] == ((i - k) % 2 ? -a[i] : a[i]));
		}
	}
	assert(bell_number(0) == Row{1} && bernoulli_number(0) == Row{1});
	assert(partition_number(0) == Row{1});
	Row p(n + 1);
	p[0] = 1;
	for (int i = 1; i <= n; ++i) for (int j = i; j <= n; ++j) p[j] += p[j - i];
	assert(partition_number(n) == p);
	auto der = montmort_number(n);
	assert(der[0] == 1 && der[1] == 0);
	for (int i = 2; i <= n; ++i) assert(der[i] == (i - 1) * (der[i - 1] + der[i - 2]));
	for (int m : {1, 2, 3, 6, 998244353, INT_MAX}) {
		auto v = montmort_number(n, m);
		assert(montmort_number(0, m) == std::vector<int>{1 % m});
		assert(montmort_number(n - 1, m) == std::vector<int>(v.begin(), v.end() - 1));
		assert(v[0] == 1 % m && v[1] == 0);
		for (int i = 2; i <= n; ++i) assert(v[i] == (i - 1) * (1LL * v[i - 1] + v[i - 2]) % m);
	}
}

static void counts() {
	std::mt19937 gen(27485);
	for (int n = 0; n <= 12; ++n) {
		std::vector<int> a(n);
		for (auto &x : a) x = gen() % 4;
		std::set<std::vector<int>> all;
		for (int mask = 1; mask < (1 << n); ++mask) {
			std::vector<int> v;
			for (int i = 0; i < n; ++i) if (mask >> i & 1) v.push_back(a[i]);
			all.insert(v);
		}
		assert(count_distinct_subsequences<long long>(a, 4) == (long long)all.size());
		for (int &x : a) x = x * 10000 - 7000;
		assert(count_distinct_subsequences(a) == mint(all.size()));
	}
	std::vector<int> ids(4096);
	std::vector<std::uint64_t> wide, narrow;
	std::vector<long long> shifted;
	for (auto &x : ids) {
		x = gen() % 521;
		wide.push_back(x * 0xf1de83e19937733dULL);
		narrow.push_back(UINT64_MAX - 12 * x);
		shifted.push_back(x ? LLONG_MAX - x : LLONG_MIN);
	}
	const auto total = count_distinct_subsequences(ids, 521);
	assert(count_distinct_subsequences(ids) == total);
	assert(count_distinct_subsequences(wide) == total);
	assert(count_distinct_subsequences(narrow) == total);
	assert(count_distinct_subsequences(shifted) == total);
	assert(count_distinct_subsequences(std::vector<bool>{true, false, true}) == 6);
	assert(count_distinct_subsequences(std::vector<std::vector<int>>{{1}, {2}, {1}}) == 6);
	assert(subset_sum_count({0, 0, 1}, 0) == Row{4});
	for (int n : {0, 1, 5, 33, 1024}) {
		std::vector<int> a(n);
		Row dp(n + 1);
		dp[0] = 1;
		for (auto &x : a) {
			x = gen() % (n + 3);
			for (int j = n; j >= x; --j) dp[j] += dp[j - x];
		}
		assert(subset_sum_count(a, n) == dp);
	}
}

static void sums() {
	for (int k = 0; k <= 16; ++k) {
		auto powers = integer_power_table(80, k);
		mint sum = 0;
		for (int n = 0; n <= 80; ++n) {
			assert(powers[n] == mint(n).pow(k));
			if (n) sum += powers[n];
			assert(sum_of_exponential_times_polynomial(1, k, n + 1) - (k == 0) == sum);
		}
		for (int r : {0, 1, -1, 2, 57}) {
			mint value = 0, weight = 1;
			for (int n = 0; n <= 80; ++n) {
				assert(sum_of_exponential_times_polynomial(r, k, n) == value);
				value += weight * powers[n];
				weight *= r;
			}
		}
	}
	assert(sum_of_exponential_times_polynomial(1, 1, LLONG_MAX % mint::mod() + 1) == mint(LLONG_MAX) * (mint(LLONG_MAX) + 1) / 2);
	for (int r : {0, 1, -1, 3, 12}) {
		Row values{3, 6, 11};
		mint sum = 0;
		for (int n = 0; n < 100; ++n) {
			assert(sum_of_exponential_times_polynomial(r, values, n) == sum);
			sum += mint(r).pow(n) * (n * n + 2 * n + 3);
		}
		for (long long n : {998244353LL, 998244354LL, LLONG_MAX}) {
			mint diff = sum_of_exponential_times_polynomial(r, values, n) - sum_of_exponential_times_polynomial(r, values, n - 1);
			assert(diff == mint(r).pow(n - 1) * (mint(n) * n + 2));
		}
		if (r == 1) continue;
		mint t = mint(1 - r).inv();
		assert(sum_of_exponential_times_polynomial_limit(r, 0) == t);
		assert(sum_of_exponential_times_polynomial_limit(r, values) == 3 * t + 2 * r * t * t + r * (1 + r) * t * t * t);
	}
	assert(sum_of_exponential_times_polynomial(2, Row{}, 4) == 0);
}

int main() {
	bell_numbers();
	numbers();
	counts();
	sums();
}
