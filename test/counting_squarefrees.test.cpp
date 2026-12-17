#define PROBLEM "https://judge.yosupo.jp/problem/counting_squarefrees"
#include "math/squarefree_count.hpp"
#include "components/fast_io.hpp"

int main() {
	FastInput input;
	FastOutput output;
	std::uint64_t n = 0;
	input.read(n);
	output.println(squarefree_count(n));
}
