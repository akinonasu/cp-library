#include "data_structure/range_mode_query.hpp"

#include <algorithm>
#include <cassert>
#include <cstdint>
#include <limits>
#include <map>
#include <random>
#include <string>
#include <vector>

template<class T, class Compare = std::less<>>
void check(const std::vector<T> &a, Compare compare = {}) {
	RangeModeQuery modes(a, compare);
	int n = int(a.size());
	assert(modes.size() == n && modes.empty() == !n);
	for (int l = 0; l < n; ++l) {
		std::map<T, int, Compare> counts(compare);
		int best = 0;
		for (int r = l + 1; r <= n; ++r) {
			best = std::max(best, ++counts[a[r - 1]]);
			auto [index, count] = modes.query_index(l, r);
			assert(l <= index && index < r);
			assert(count == best && counts[a[index]] == best);
			auto [value, freq] = modes.query(l, r);
			assert(value == a[index] && freq == count);
		}
	}
}

int main() {
	check<int>({});
	check<int>({7});
	check<int>({1, 3, 5, 7, 8, 4, 2, 1, 1, 6},
		[](int x, int y) { return (x & 1) < (y & 1); });
	check<std::int64_t>({-1, INT64_MIN, 0, INT64_MAX, INT64_MIN, INT64_MAX, -1});
	check<std::string>({"x", "y", "bb", "cc", "a", "z", "d", "aa", "eee"},
		[](const auto &a, const auto &b) { return a.size() < b.size(); });
	check<bool>({true, false, true, false, false});
	for (int code = 0; code < 2187; ++code) {
		std::vector<int> a(7);
		int x = code;
		for (int &v : a) v = x % 3, x /= 3;
		check(a);
	}
	std::mt19937 rng(137);
	for (int sigma : {1, 2, 11, 33, 70, 500, 10000}) {
		std::vector<int> a(393);
		for (int &x : a) x = int(rng() % sigma) - sigma / 2;
		check(a);
		for (int i = 0; i < 80; ++i) a[rng() % a.size()] = std::numeric_limits<int>::min();
		check(a);
	}
	std::vector<int> a(4000);
	for (int &x : a) x = int(rng() % 100);
	RangeModeQuery mode(a);
	for (int t = 0; t < 3000; ++t) {
		int l = rng() % a.size(), r = l + 1 + rng() % (a.size() - l);
		int freq[100]{};
		for (int i = l; i < r; ++i) ++freq[a[i]];
		auto [v, c] = mode.query(l, r);
		assert(c == *std::max_element(freq, freq + 100) && freq[v] == c);
	}
	mode.build({5, 1, 2, 3});
	assert(mode.query(0, 4).second == 1);
	mode.build(std::vector<int>(100000, 9));
	assert(mode.query(1, 99999).second == 99998);
	for (int repeats : {65535, 65536}) {
		a.assign(repeats, 0);
		for (int j = 0; j < 40; ++j)
			for (int x = 1; x <= 32; ++x) a.push_back(x);
		mode.build(a);
		assert(mode.query(0, mode.size()) == std::make_pair(0, repeats));
		for (int l = repeats - 45; l < repeats + 5; ++l) {
			int r = mode.size() - 1;
			auto [i, f] = mode.query_index(l, r);
			assert(l <= i && i < r && f == std::max(40, repeats - l));
			assert(std::count(a.begin() + l, a.begin() + r, a[i]) == f);
		}
	}
	mode.clear();
	assert(mode.empty());
}
