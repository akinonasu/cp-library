#include <algorithm>
#include <bit>
#include <cstdint>
#include <iostream>
#include <string>
#include <vector>

using U = std::uint64_t;
using W = __uint128_t;

bool passes(U n, U base) {
	int s = std::countr_zero(n - 1);
	U x = 1;
	for (U e = (n - 1) >> s; e; e >>= 1) {
		if (e & 1) x = W(x) * base % n;
		base = W(base) * base % n;
	}
	if (x == 1) return true;
	for (int i = 0; i < s; ++i) {
		if (x == n - 1) return true;
		x = W(x) * x % n;
	}
	return false;
}

int main() {
	std::ios::sync_with_stdio(false);
	std::cin.tie(nullptr);
	std::vector<std::vector<U>> buckets(1 << 17);
	U previous = 0;
	int count = 0;
	for (U n; std::cin >> n;) {
		if (n <= previous || !(n & 1)) return 1;
		previous = n;
		if (n < (U(1) << 32) || n >= (U(1) << 60)) continue;
		buckets[n * 0x9e3779b97f4a7c15ULL >> 47].push_back(n);
		++count;
	}
	if (!std::cin.eof() || count != 9210628) return 1;
	const std::string alphabet = "!#$%&'()+,.0123456789:;=@ABCDEFGHIJKLMNOPQRSTUVWXYZ[]^_abcdefghijklmnopqrstuvwxyz|~";

	std::string high(8192, 0), low(131072, 0);
	for (int g = 0; g < 8192; ++g) {
		for (char h : alphabet) {
			int i = g * 16;
			for (; i < (g + 1) * 16; ++i) {
				auto it = std::find_if(alphabet.begin(), alphabet.end(), [&](char l) {
					U base = 256 * h + l;
					return std::none_of(buckets[i].begin(), buckets[i].end(), [&](U n) { return passes(n, base); });
				});
				if (it == alphabet.end()) break;
				low[i] = *it;
			}
			if (i == (g + 1) * 16) {
				high[g] = h;
				break;
			}
		}
		if (!high[g]) return 1;
	}

	std::cout << R"(#ifndef CP_IS_PRIME_BATCH_BASES_HPP
#define CP_IS_PRIME_BATCH_BASES_HPP

#include <cstdint>

namespace is_prime_batch_detail {
inline constexpr char high[] =
)";
	for (std::size_t i = 0; i < high.size(); i += 128)
		std::cout << "\t\"" << high.substr(i, 128) << '"' << (i + 128 == high.size() ? ";\n" : "\n");
	std::cout << "\ninline constexpr char low[][257] = {\n";
	for (std::size_t i = 0; i < low.size(); i += 256) std::cout << "\t\"" << low.substr(i, 256) << "\",\n";
	std::cout << R"(};

inline constexpr std::uint32_t second_base(std::uint64_t n) {
	const unsigned i = n * 0x9e3779b97f4a7c15ULL >> 47;
	return (high[i >> 4] << 8) | low[i >> 8][i & 255];
}
}

#endif
)";
}
