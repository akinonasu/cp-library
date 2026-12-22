#define PROBLEM "https://judge.yosupo.jp/problem/addition_of_big_integers"
#include "math/bigint_add.hpp"
#include "fixtures/bigint_batch_io.hpp"

int main() {
	return run_bigint_batch<6 << 20>([](auto input, auto buffer) { return bigint_add_batch(input, buffer); });
}
