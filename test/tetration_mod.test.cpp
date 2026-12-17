#define PROBLEM "https://judge.yosupo.jp/problem/tetration_mod"
#include "math/tetration_mod.hpp"
#include "components/fast_io.hpp"

int main() {
	FastInput input;
	FastOutput output;
	int t = 0;
	input.read(t);
	while (t--) {
		std::uint64_t a = 0, b = 0, m = 0;
		input.read(a), input.read(b), input.read(m);
		output.println(tetration_mod(a, b, m));
	}
}
