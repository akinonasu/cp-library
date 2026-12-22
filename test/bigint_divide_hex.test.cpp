#define PROBLEM "https://judge.yosupo.jp/problem/division_of_hex_big_integers"
#include "math/bigint_hex.hpp"
#include "fixtures/bigint_batch_io.hpp"

int main() {
	return run_bigint_batch<7 << 20, 2>([](auto input, auto buffer) { return bigint_divmod_hex_batch(input, buffer); });
}
