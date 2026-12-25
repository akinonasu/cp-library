#include "math/subset_sum.hpp"
#include <cassert>
#include <numeric>
#include <random>

static void check(const std::vector<int> &a) {
	const SubsetSum sums(a);
	const int total = std::accumulate(a.begin(), a.end(), 0);
	assert(sums.total() == total);
	std::vector<int> first(total + 1, -1);
	first[0] = 0;
	for (int i = 0; i < int(a.size()); ++i)
		for (int s = total; s >= a[i]; --s)
			if (first[s] < 0 && first[s - a[i]] >= 0) first[s] = i + 1;
	for (int s = -1; s <= total + 1; ++s) {
		const int expected = s < 0 || s > total ? -1 : first[s];
		assert(sums.first_prefix(s) == expected);
		assert(sums.contains(s) == (expected >= 0));
		auto indices = sums.restore(s);
		assert(indices.has_value() == (expected >= 0));
		if (!indices) continue;
		int prev = -1, sum = 0;
		for (int i : *indices) {
			assert(prev < i && i < expected && a[i] > 0);
			prev = i;
			sum += a[i];
		}
		assert(sum == s && prev + 1 == expected);
	}
}

int main() {
	check({0, 6, 12, 0, 30, 6, 54, 120, 6, 12});
	check({8, 4, 2, 1, 16, 64, 32, 128});
	check({0, 0, 7, 0, 0, 0, 14, 0, 0});
	check({2, 0, 4, 0, 6, 0});
	check({30, 60, 90, 5, 2, 1, 7});
	for (int code = 0; code < 21845; ++code) {
		std::vector<int> a;
		for (int x = code; x; x = (x - 1) / 4) a.push_back((x - 1) % 4);
		check(a);
	}
	std::mt19937 rng(12345);
	for (int t = 0; t < 500; ++t) {
		std::vector<int> a(rng() % 50);
		for (int &x : a) x = rng() % 100;
		check(a);
	}
	for (int n : {255, 256, 65535, 65536, 100000}) {
		std::vector<int> a(n);
		a[0] = 5;
		a[n - 2] = 8;
		a[n - 1] = 3;
		check(a);
		for (int &x : a) x *= 2;
		check(a);
	}
	const SubsetSum large({0, 600000000, 900000000, 0, 600000000});
	assert(large.total() == 2100000000);
	assert(large.first_prefix(1200000000) == 5);
	assert(large.restore(1200000000) == std::vector<int>({1, 4}));
	assert(!large.contains(300000000) && !large.restore(900000001));
	const SubsetSum limit({INT_MAX});
	assert(limit.total() == INT_MAX && limit.contains(INT_MAX));
	assert(!limit.contains(INT_MAX - 1) && limit.first_prefix(0) == 0);
	const SubsetSum ones(std::vector<int>(200000, 1));
	assert(ones.restore(200000)->size() == 200000);
	assert(!ones.contains(INT_MIN) && !ones.contains(INT_MAX));
	try {
		SubsetSum bad({2, -1});
		assert(false);
	} catch (const std::invalid_argument &) {}
	try {
		SubsetSum bad({INT_MAX, 1});
		assert(false);
	} catch (const std::length_error &) {}
}
