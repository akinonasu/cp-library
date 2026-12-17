#include "string/prefix_function.hpp"
#include <cstdint>
#include <cstdlib>
#include <random>
#include <string>
#include <string_view>
#include <vector>

void require(bool value) { if (!value) std::abort(); }

template<class Sequence>
void check(const Sequence &s) {
	int n = int(s.size());
	std::vector<int> pi(n), b, p;
	for (int i = 1; i <= n; ++i) for (int j = 1; j < i; ++j) {
		if (std::equal(s.begin(), s.begin() + j, s.begin() + i - j)) {
			pi[i - 1] = j;
			if (i == n) b.push_back(j);
		}
	}
	for (int i = 1; i <= n; ++i)
		if (std::equal(s.begin(), s.end() - i, s.begin() + i)) p.push_back(i);
	require(prefix_function(s) == pi);
	require(borders(s) == b);
	require(periods(s) == p);
	require(minimum_period(s) == (p.empty() ? 0 : p[0]));
}

int main() {
	require(prefix_function("ababa") == std::vector<int>({0, 0, 1, 2, 3}));
	for (unsigned mask = 1; mask < (1U << 12); ++mask) {
		std::string s;
		for (unsigned x = mask; x > 1; x /= 2) s.push_back(x % 2 ? '\0' : char(255));
		check(std::string_view(s));
	}
	std::mt19937_64 rng(61411);
	for (int i = 0; i < 200; ++i) {
		std::vector<std::uint64_t> s(rng() % 100);
		for (auto &x : s) x = UINT64_MAX - rng() % (i % 8 + 1);
		check(s);
		check(std::span(s));
	}
	std::string periodic(200000, 'a');
	periodic.back() = 'b';
	require(minimum_period(periodic) == 200000);
	require(borders(periodic).empty());
}
