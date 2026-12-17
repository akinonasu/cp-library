#define PROBLEM "https://judge.yosupo.jp/problem/kth_root_mod"
#include "math/kth_root_mod.hpp"
#include "components/fast_io.hpp"

int main() {
	FastInput input;
	FastOutput output;
	int t = 0;
	input.read(t);
	while (t--) {
		std::uint64_t k = 0, a = 0, p = 0;
		input.read(k), input.read(a), input.read(p);
		auto root = kth_root_mod(a, k, p);
		if (root) output.println(*root);
		else output.println(-1);
	}
}
