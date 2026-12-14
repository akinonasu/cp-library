#include "string/distinct_substrings.hpp"
#include "string/lcp_array.hpp"
#include "string/suffix_array.hpp"
#include <cassert>
#include <cstdint>
#include <random>
#include <set>
#include <string>
#include <string_view>

void brute(std::string_view s) {
	std::set<std::string_view> words;
	for (std::size_t i = 0; i < s.size(); ++i)
		for (std::size_t j = i + 1; j <= s.size(); ++j) words.insert(s.substr(i, j - i));
	assert(distinct_substrings(s) == words.size());
}

std::uint64_t check(std::string_view s) {
	std::uint64_t expected = std::uint64_t(s.size()) * (s.size() + 1) / 2;
	for (int h : lcp_array(s, suffix_array(s))) expected -= h;
	assert(distinct_substrings(s) == expected);
	return expected;
}

int main() {
	brute({});
	brute("banana");
	brute(std::string_view("ab\0ab\xff", 6));
	for (int n = 1; n <= 10; ++n) {
		for (int bits = 0; bits < (1 << n); ++bits) {
			std::string s(n, 0);
			for (int i = 0; i < n; ++i) s[i] = (bits >> i & 1) ? 'a' : 'b';
			brute(s);
		}
	}

	std::mt19937 rng(817);
	for (int sigma : {2, 3, 4, 5, 8, 10, 16, 26, 32, 63, 128, 256}) {
		std::string s(8200, 0);
		for (char &c : s) c = char((rng() % sigma) * 137);
		for (int n : {4095, 4096, 4097, 8191, 8192, 8193}) check(std::string_view(s).substr(1, n));
		s.back() = char(137);
		s[s.size() - 2] = char(255);
		check(s);
	}

	const char *gaps[] = {"", "a", "ab", "ba", "aba", "baba", "ababa", "babababa"};
	for (char separator : {'\0', 'z', char(255)}) {
		std::string s;
		for (int i = 0; i < 2500; ++i) {
			s += gaps[rng() % 8];
			s += separator;
		}
		auto expected = check(s);
		assert(distinct_substrings_detail::gaps(s, separator) == expected);
		check(s + "aba");
	}
	std::string s(100000, 'a');
	assert(distinct_substrings(s) == s.size());
	s.back() = 'b';
	assert(distinct_substrings(s) == 2 * s.size() - 1);
	for (char &c : s) c = char(rng() % 26);
	assert(distinct_substrings(s) > UINT32_MAX);
	check(s);
	s.resize(4096);
	check(s + s + s);
	for (int period : {2, 3, 5, 31, 64, 65, 255, 256, 257}) {
		std::string repeat;
		while (repeat.size() < 4096) repeat += s.substr(0, period);
		repeat.resize(4096);
		check(repeat);
		repeat.back() ^= 1;
		check(repeat);
	}
	for (int i = 0; i < 5000; ++i) s += "abacaba";
	check(s);
}
