#define PROBLEM "https://judge.yosupo.jp/problem/bernoulli_number"
#include "math/bernoulli_number.hpp"
#include "components/fps_write.hpp"

int main() {
	FastInput input;
	FastOutput output;
	int n; input.read(n);
	const auto result = bernoulli_number(n);
	fps_detail::write_coefficients(output, result.data(), result.size());
}
