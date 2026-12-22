#define PROBLEM "https://judge.yosupo.jp/problem/division_of_big_integers"
#include "math/bigint_divmod.hpp"
#include "fixtures/bigint_batch_io.hpp"

int main() {
	return run_bigint_batch<9 << 20, 2>([](auto input, auto buffer) { return bigint_divmod_batch(input, buffer); });
}
