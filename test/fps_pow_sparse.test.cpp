#define PROBLEM "https://judge.yosupo.jp/problem/pow_of_formal_power_series_sparse"
#include "fixtures/fps_sparse_io.hpp"

int main() {
	FastInput input;
	FastOutput output;
	int n = 0, k = 0;
	long long exponent = 0;
	input.read(n), input.read(k), input.read(exponent);
	auto a = read_sparse_fps(input, k, n);
	write_fps(output, a.pow(exponent));
}
