#define PROBLEM "https://judge.yosupo.jp/problem/convolution_mod"
#include "fps/convolution_io.hpp"

int main() {
	FastInput input;
	FastOutput output;
	int n = 0, m = 0;
	input.read(n);
	input.read(m);
	convolution_io(input, output, n, m);
}
