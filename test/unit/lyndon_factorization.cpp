#include "string/lyndon_factorization.hpp"
#include <algorithm>
#include <cstdlib>
#include <random>
#include <string>
#include <vector>

void require(bool value) { if (!value) std::abort(); }

template<class T>
std::vector<int> brute(const std::vector<T> &s) {
	std::vector<int> result{0};
	int n = int(s.size());
	for (int i = 0; i < n;) {
		int end = i + 1;
		for (int j = i + 2; j <= n; ++j) {
			bool lyndon = true;
			for (int k = i + 1; k < j && lyndon; ++k)
				lyndon = std::lexicographical_compare(s.begin() + i, s.begin() + j, s.begin() + k, s.begin() + j);
			if (lyndon) end = j;
		}
		result.push_back(i = end);
	}
	return result;
}

int main() {
	require(lyndon_factorization("") == std::vector<int>{0});
	for (int i = 1; i < (1 << 13); ++i) {
		std::string s;
		for (int x = i; x > 1; x >>= 1) s.push_back(x % 2 ? char(255) : '\0');
		auto expected = brute(std::vector<unsigned char>(s.begin(), s.end()));
		require(lyndon_factorization(s) == expected);
		require(lyndon_factorization(std::span(s)) == expected);
	}
	std::mt19937 rng(406238);
	for (int i = 0; i < 800; ++i) {
		std::vector<int> s(rng() % 30);
		for (auto &x : s) x = int(rng() % (i % 8 + 1)) - 4;
		require(lyndon_factorization(s) == brute(s));
	}
	std::string s(100000, 'a');
	require(lyndon_factorization(s).size() == 100001);
	s.back() = 'b';
	require(lyndon_factorization(s) == std::vector<int>({0, 100000}));
}
