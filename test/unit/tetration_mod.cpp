#include "math/tetration_mod.hpp"
#include <array>
#include <cassert>
#include <cstdint>
#include <vector>

namespace {
using U = std::uint64_t;
constexpr int limit = 150;
using Row = std::array<int, limit + 1>;

void check(int a) {
	std::array<std::vector<int>, limit + 1> powers;
	Row period{}, previous{};
	for (int m = 1; m <= limit; ++m) {
		std::vector<int> at(m, -1);
		int x = previous[m] = 1 % m;
		while (at[x] == -1) {
			at[x] = int(powers[m].size());
			powers[m].push_back(x);
			x = x * a % m;
		}
		period[m] = int(powers[m].size()) - at[x];
	}
	int capped = 1;
	for (int h = 0; h <= 9; ++h) {
		Row next{};
		for (int m = 1; m <= limit; ++m) {
			assert(tetration_mod(a, h, m) == U(previous[m]));
			if (h == 9) assert(tetration_mod(a, UINT64_MAX, m) == U(previous[m]));
			const int p = period[m], n = int(powers[m].size());
			int index = capped < n ? capped : n - p + (previous[p] + n * p - n) % p;
			next[m] = powers[m][index];
		}
		previous = next;
		int x = 1;
		for (int i = 0; i < capped && x < limit; ++i) x *= a;
		capped = x;
	}
}
}

int main() {
	for (int a = 0; a <= 36; ++a) check(a);
	assert(tetration_mod(2, 4, U(1) << 63) == 65536);
	assert(tetration_mod(2, 5, U(1) << 63) == 0);
	assert(tetration_mod(2, 5, UINT64_MAX - 1) == 65536);
	assert(tetration_mod(3, 4, UINT64_MAX) == 1902054596231801802ULL);
	assert(tetration_mod(3, 4, UINT64_MAX - 1) == 11851710114068785925ULL);
	assert(tetration_mod(3, 4, 18446744073709551557ULL) == 4406093712132408690ULL);
	assert(tetration_mod(UINT64_MAX, 2, 18446744073709551557ULL) == 4959809447704153900ULL);
}
