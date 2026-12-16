#define PROBLEM "https://judge.yosupo.jp/problem/lyndon_factorization"
#include "components/fast_io.hpp"
#include "string/lyndon_factorization.hpp"

int main() {
	FastInput input;
	FastOutput output;
	for (int i : lyndon_factorization(input.token())) {
		if (i) output.write(' ');
		output.write(unsigned(i));
	}
	output.write('\n');
}
