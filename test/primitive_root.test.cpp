#define PROBLEM "https://judge.yosupo.jp/problem/primitive_root"
#include "math/primitive_root.hpp"
#include "components/fast_io.hpp"

int main() {
	FastInput input;
	FastOutput output;
	int q = 0;
	input.read(q);
	std::uint64_t previous = 0, root = 0;
	while (q--) {
		std::uint64_t p = 0;
		input.read(p);
		if (p != previous) root = primitive_root(p), previous = p;
		output.println(root);
	}
}
