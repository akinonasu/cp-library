#define PROBLEM "https://judge.yosupo.jp/problem/convolution_mod"
#include "../convolution/convolution.hpp"
#include "fixtures/fps_small_io.hpp"

int main() {
	FpsInput input;
	FpsOutput output;
	int n = 0, m = 0; input.read(n); input.read(m);
	auto a = read_series<fps>(input, n), b = read_series<fps>(input, m);
	write_series(output, convolution(a, b));
}
