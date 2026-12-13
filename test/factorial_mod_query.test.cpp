#define PROBLEM "https://judge.yosupo.jp/problem/many_factorials"
#include "math/factorial_mod_query.hpp"
#include "components/fast_io.hpp"

int main() {
	FastInput input;
	FastOutput output;
	int t = 0;
	input.read(t);
	FactorialMod factorial(998244353);
	while (t--) {
		unsigned n = 0;
		input.read(n);
		output.println(factorial(n));
	}
}
