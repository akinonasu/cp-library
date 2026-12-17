#define PROBLEM "https://judge.yosupo.jp/problem/prefix_sum_of_polynomial"
#include "fps/prefix_sum_of_polynomial.hpp"
#include "test/fixtures/fps_bulk_io.hpp"

int main() {
	FastInput input;
	FastOutput output;
	int n = 0;
	input.read(n);
	write_fps(output, prefix_sum_of_polynomial(read_fps(input, n)));
}
