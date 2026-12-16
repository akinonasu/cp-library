#include "string/double_ended_eertree.hpp"
#include <algorithm>
#include <cstdlib>
#include <random>
#include <set>
#include <string>
#include <string_view>

void require(bool value) { if (!value) std::abort(); }

void check(const DoubleEndedEertree &tree, std::string_view s) {
	std::set<std::string_view> found;
	int prefix = 0, suffix = 0, n = int(s.size());
	std::uint64_t total = 0;
	for (int i = 0; i < n; ++i) for (int j = i + 1; j <= n; ++j) {
		auto t = s.substr(i, j - i);
		if (!std::equal(t.begin(), t.end(), t.rbegin())) continue;
		++total;
		found.insert(t);
		if (!i) prefix = j;
		if (j == n) suffix = std::max(suffix, j - i);
	}
	require(tree.size() == n && tree.empty() == s.empty());
	require(tree.distinct_count() == int(found.size()) && tree.palindrome_count() == total);
	require(tree.longest_prefix() == prefix && tree.longest_suffix() == suffix);
}

void explore(DoubleEndedEertree &tree, std::string &s, int depth) {
	check(tree, s);
	if (!depth) return;
	for (char c : {'\0', char(255)}) {
		tree.push_front(c);
		s.insert(s.begin(), c);
		explore(tree, s, depth - 1);
		tree.pop_front();
		s.erase(s.begin());
		tree.push_back(c);
		s.push_back(c);
		explore(tree, s, depth - 1);
		tree.pop_back();
		s.pop_back();
	}
}

int main() {
	DoubleEndedEertree tree;
	std::string s;
	explore(tree, s, 8);
	std::mt19937 rng(213580);
	for (int sigma : {1, 2, 3, 26, 256}) {
		for (int i = 0; i < 3000; ++i) {
			bool push = s.empty() || (s.size() < 36 && rng() % 2);
			bool front = rng() % 2;
			char c = char(rng() % sigma);
			if (push && front) tree.push_front(c), s.insert(s.begin(), c);
			else if (push) tree.push_back(c), s.push_back(c);
			else if (front) tree.pop_front(), s.erase(s.begin());
			else tree.pop_back(), s.pop_back();
			if (i == 500) tree.reserve(80);
			check(tree, s);
		}
	}
	while (!tree.empty()) tree.pop_front();
	check(tree, "");
	constexpr int n = 100000;
	tree.reserve(n + 1);
	for (int i = 0; i < n; ++i) tree.push_back('a');
	require(tree.palindrome_count() == std::uint64_t(n) * (n + 1) / 2);
	for (int i = 0; i < n; ++i) {
		tree.push_back('b');
		require(tree.longest_suffix() == 1 && tree.longest_prefix() == n);
		tree.pop_back();
		tree.pop_front();
		tree.push_back('a');
		require(tree.distinct_count() == n && tree.longest_prefix() == n && tree.longest_suffix() == n);
	}
}
