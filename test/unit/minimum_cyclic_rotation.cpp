#include "string/minimum_cyclic_rotation.hpp"
#include <algorithm>
#include <cstdlib>
#include <random>
#include <string>
#include <vector>

void require(bool value) { if (!value) std::abort(); }

template<class Sequence>
int brute(Sequence s) {
	Sequence best = s;
	int index = 0;
	for (int i = 1; i < int(s.size()); ++i) {
		std::rotate(s.begin(), s.begin() + 1, s.end());
		if (s < best) best = s, index = i;
	}
	return index;
}

int main() {
	auto rotation = &minimum_cyclic_rotation<std::string>;
	require(rotation("aba") == 2);
	require(minimum_cyclic_rotation("") == 0);
	require(minimum_cyclic_rotation("baba") == 1);
	for (int i = 1; i < (1 << 14); ++i) {
		std::string s;
		for (int x = i; x > 1; x >>= 1) s.push_back(x % 2 ? char(255) : '\0');
		int expected = brute(s);
		require(minimum_cyclic_rotation(s) == expected);
		require(minimum_cyclic_rotation(std::span(s)) == expected);
	}
	std::mt19937 rng(92647);
	for (int i = 0; i < 1000; ++i) {
		std::vector<int> s(rng() % 100);
		for (auto &x : s) x = int(rng() % (i % 11 + 1)) - 5;
		require(minimum_cyclic_rotation(s) == brute(s));
	}
	std::string s(200000, 'a');
	require(minimum_cyclic_rotation(s) == 0);
	s[123] = 'b';
	require(minimum_cyclic_rotation(s) == 124);
}
