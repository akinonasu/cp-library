#include "string/kmp.hpp"
#include <algorithm>
#include <cstdlib>
#include <random>
#include <string>

void require(bool value) { if (!value) std::abort(); }

template<class S, class T>
void check(const S &s, const T &p) {
	std::vector<int> expected;
	for (int i = 0; i + int(p.size()) <= int(s.size()); ++i)
		if (std::equal(p.begin(), p.end(), s.begin() + i)) expected.push_back(i);
	require(kmp_search(s, p) == expected);
}

std::string word(int x) {
	std::string result;
	for (; x > 1; x >>= 1) result.push_back(x % 2 ? char(128) : '\0');
	return result;
}

struct Symbol {
	int key;
	friend int operator==(Symbol a, Symbol b) { return a.key == b.key ? 2 : 0; }
};

int main() {
	std::vector<Symbol> text(4, Symbol{1}), pattern(2, Symbol{1});
	require(prefix_function(pattern) == std::vector<int>({0, 1}));
	check(text, pattern);
	require(kmp_search("ababa", "aba") == std::vector<int>({0, 2}));
	require(kmp_search("", "") == std::vector<int>{0});
	for (int i = 1; i < 256; ++i) for (int j = 1; j < 64; ++j) check(word(i), word(j));
	std::mt19937 rng(95171);
	for (int i = 0; i < 500; ++i) {
		std::vector<int> s(rng() % 300), p(rng() % 30);
		for (int &x : s) x = int(rng() % 4) - 2;
		for (int &x : p) x = int(rng() % 4) - 2;
		check(std::span(s), p);
	}
	std::string s(200000, 'x'), p(100000, 'x');
	auto matches = kmp_search(s, p);
	require(matches.size() == 100001 && matches.front() == 0 && matches.back() == 100000);
	p.back() = 'y';
	require(kmp_search(s, p).empty());
}
