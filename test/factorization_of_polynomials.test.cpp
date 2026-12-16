#define PROBLEM "https://judge.yosupo.jp/problem/factorization_of_polynomials"
#include "fps/polynomial_factorization.hpp"
#include "math/modint.hpp"
#include "fixtures/fps_small_io.hpp"

int main() {
	FpsInput input;
	FpsOutput output;
	int n = 0, p = 0;
	input.read(n), input.read(p);
	using T = DynamicModint<>;
	T::set_mod(p);
	auto factors = polynomial_factorization(read_series<std::vector<T>>(input, n + 1));
	output.write(unsigned(factors.size()));
	output.write('\n');
	for (auto &[g, e] : factors) {
		output.write(unsigned(e)), output.write(' ');
		output.write(unsigned(g.size() - 1)), output.write(' ');
		write_series(output, g);
	}
}
