#define PROBLEM "https://judge.yosupo.jp/problem/multiplication_of_hex_big_integers"
#include "math/bigint_hex.hpp"
#include "fixtures/bigint_batch_io.hpp"

int main() {
	return run_bigint_batch<4 << 20>([](auto input, auto buffer) { return bigint_multiply_hex_batch(input, buffer); });
}
