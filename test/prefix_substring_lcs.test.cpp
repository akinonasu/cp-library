#define PROBLEM "https://judge.yosupo.jp/problem/prefix_substring_lcs"
#include "components/fast_io.hpp"
#include "string/prefix_substring_lcs.hpp"
#include <string>

int main() {
	FastInput input;
	FastOutput output;
	int q = 0;
	std::string s, t;
	input.read(q);
	input.read(s);
	input.read(t);
	PrefixSubstringLCS lcs(s, t);
	while (q--) {
		int a = 0, l = 0, r = 0;
		input.read(a);
		input.read(l);
		input.read(r);
		output.println(unsigned(lcs.query(a, l, r)));
	}
}
