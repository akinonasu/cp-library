#define PROBLEM "https://judge.yosupo.jp/problem/polynomial_composite_set_power_series"
#include "fps/set_power_series.hpp"
#include "test/fixtures/mint_io.hpp"
#include "components/fps_write.hpp"
#include <vector>

int main() {
	FastInput input;
	FastOutput output;
	int m = 0, n = 0;
	input.read(m);
	input.read(n);
	std::vector<mint> f(m), s(1 << n);
	read_mints(input, f);
	read_mints(input, s);
	const auto result = sps_compose(f, s);
	fps_detail::write_coefficients(output, result.data(), result.size());
}
