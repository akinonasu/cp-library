#include "string/prefix_substring_lcs.hpp"
#include <algorithm>
#include <cstdlib>
#include <random>
#include <string>
#include <vector>

void require(bool value) { if (!value) std::abort(); }

template<class S, class T>
int brute(const S &s, const T &t, int a, int l, int r) {
	std::vector<int> dp(a + 1);
	for (int j = l; j < r; ++j) {
		int previous = 0;
		for (int i = 0; i < a; ++i) {
			int old = dp[i + 1];
			dp[i + 1] = s[i] == t[j] ? previous + 1 : std::max(dp[i], old);
			previous = old;
		}
	}
	return dp[a];
}

std::string word(int mask) {
	std::string s;
	while (mask > 1) {
		s.push_back(mask % 2 ? '\0' : char(255));
		mask >>= 1;
	}
	return s;
}

int main() {
	for (int i = 1; i < 64; ++i) for (int j = 1; j < 64; ++j) {
		auto s = word(i), t = word(j);
		PrefixSubstringLCS index(s, t);
		for (int a = 0; a <= int(s.size()); ++a)
			for (int r = 0; r <= int(t.size()); ++r)
				for (int l = 0; l <= r; ++l)
					require(index.query(a, l, r) == brute(s, t, a, l, r));
	}
	std::mt19937 rng(411373);
	for (int n : {15, 16, 17, 128, 1000, 2047, 2048, 2049, 4096, 4097, 65537}) {
		std::vector<long long> s(13), t(n);
		for (auto &x : s) x = (rng() % 32) * 100000000000LL - 1;
		for (auto &x : t) x = (rng() % 32) * 100000000000LL - 1;
		PrefixSubstringLCS index(std::span<const long long, 13>(s), t);
		for (int it = 0; it < 80; ++it) {
			int a = rng() % (s.size() + 1), l = rng() % (n + 1), r = rng() % (n + 1);
			if (l > r) std::swap(l, r);
			if (it == 0) a = int(s.size()), l = 0, r = n;
			require(index.query(a, l, r) == brute(s, t, a, l, r));
		}
	}
	std::string s(2111, 'a');
	PrefixSubstringLCS index(s, s);
	for (int i = 0; i < 10000; ++i) {
		int a = rng() % 2112, l = rng() % 2112, r = rng() % 2112;
		if (l > r) std::swap(l, r);
		require(index.query(a, l, r) == std::min(a, r - l));
	}
}
