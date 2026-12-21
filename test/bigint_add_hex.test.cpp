#define PROBLEM "https://judge.yosupo.jp/problem/addition_of_hex_big_integers"
#include "math/bigint_add.hpp"
#include "fixtures/bigint_batch_io.hpp"

int main() {
	return run_bigint_batch<4 << 20>([](auto input, auto buffer) { return bigint_add_hex_batch(input, buffer); });
}
