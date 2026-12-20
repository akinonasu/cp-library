#include "data_structure/dynamic_lis.hpp"
#include "sequence/lis.hpp"

#include <algorithm>
#include <cassert>
#include <functional>
#include <limits>
#include <numeric>
#include <random>
#include <string>
#include <vector>

template<class Compare>
int quadratic(const std::vector<int> &a, Compare less) {
	std::vector<int> dp(a.size(), 1);
	int ans = 0;
	for (int i = 0; i < int(a.size()); ++i) {
		for (int j = 0; j < i; ++j)
			if (less(a[j], a[i])) dp[i] = std::max(dp[i], dp[j] + 1);
		ans = std::max(ans, dp[i]);
	}
	return ans;
}

template<class Compare>
void check(Compare less, int capacity) {
	std::vector<int> a;
	DynamicLIS<int, Compare> d(capacity, less);
	std::mt19937 rng(587);
	for (int i = 0; i < 2500; ++i) {
		int op = a.empty() ? 0 : rng() % 3;
		if (a.size() >= 75 && op == 0) op = 1;
		int p = rng() % (a.size() + (op == 0)), x = int(rng() % 21) - 10;
		int ans;
		if (op == 0) {
			a.insert(a.begin() + p, x);
			ans = d.insert(p, x);
		} else if (op == 1) {
			a.erase(a.begin() + p);
			ans = d.erase(p);
		} else {
			a[p] = x;
			ans = d.set(p, x);
		}
		assert(d.size() == int(a.size()) && d.empty() == a.empty());
		assert(ans == d.length() && ans == quadratic(a, less));
		for (int j = 0; j < d.size(); ++j) assert(d.get(j) == a[j]);
	}
}

int main() {
	check(std::less<>(), 0);
	check(std::greater<>(), 100);
	DynamicLIS<std::string> words(std::vector<std::string>{"a", "a", "c"});
	assert(words.length() == 2);
	auto copy = words;
	assert(copy.insert(2, "b") == 3 && words.length() == 2);
	words = copy;
	copy.clear();
	assert(copy.empty() && !copy.length() && words.length() == 3);
	assert(copy.insert(0, "x") == 1);
	auto moved = std::move(copy);
	assert(moved.get(0) == "x" && copy.empty() && copy.length() == 0);
	assert(copy.insert(0, "y") == 1);
	std::vector<int> a(1024);
	std::iota(a.begin(), a.end(), 0);
	DynamicLIS<int> d(a, 1536);
	assert(d.length() == 1024);
	std::mt19937 rng(777);
	for (int i = 0; i < 2400; ++i) {
		int p = i < 600 ? 0 : int(rng() % a.size());
		int x = i % 5 ? int(rng()) : std::numeric_limits<int>::min();
		if (i < 400) {
			d.insert(p, x);
			a.insert(a.begin() + p, x);
		} else if (i < 800) {
			d.erase(p);
			a.erase(a.begin() + p);
		} else {
			d.set(p, x);
			a[p] = x;
		}
		assert(d.length() == lis_length(a));
	}
	while (!a.empty()) {
		a.pop_back();
		assert(d.erase(d.size() - 1) == lis_length(a));
	}
	assert(d.empty());
}
