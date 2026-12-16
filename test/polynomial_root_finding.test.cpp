#define PROBLEM "https://judge.yosupo.jp/problem/polynomial_root_finding"
#include "fps/polynomial_roots.hpp"
#include "fixtures/fps_small_io.hpp"

int main() {
	FpsInput input;
	FpsOutput output;
	int n = 0;
	input.read(n);
	auto roots = polynomial_roots(read_series<fps>(input, n + 1));
	output.write(unsigned(roots.size()));
	output.write('\n');
	write_series(output, roots);
}
