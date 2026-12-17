#define PROBLEM "https://judge.yosupo.jp/problem/sqrt_of_formal_power_series_sparse"
#include "fixtures/fps_sparse_io.hpp"

int main() {
	FastInput input;
	FastOutput output;
	int n = 0, k = 0;
	input.read(n), input.read(k);
	auto a = read_sparse_fps(input, k);
	const auto root = a.sqrt(n);
	if (root.empty()) output.println(-1);
	else write_fps(output, root);
}
