#define PROBLEM "https://judge.yosupo.jp/problem/factorize"
#include "math/factorize.hpp"
#include "components/fast_io.hpp"
#include <cstdint>

int main() {
	FastInput input;
	FastOutput output;
	int q = 0;
	input.read(q);
	while (q--) {
		std::uint64_t n = 0;
		input.read(n);
		auto factors = factorize(n);
		output.write(static_cast<int>(factors.size()));
		for (auto p : factors) {
			output.write(' ');
			output.write(p);
		}
		output.write('\n');
	}
}
