#define PROBLEM "https://judge.yosupo.jp/problem/exp_of_set_power_series"
#include "fps/set_power_series.hpp"
#include "test/fixtures/mint_io.hpp"
#include "components/fps_write.hpp"
#include <vector>

int main() {
	FastInput input;
	FastOutput output;
	int n = 0;
	input.read(n);
	std::vector<mint> s(1 << n);
	read_mints(input, s);
	const auto result = sps_exp(s);
	fps_detail::write_coefficients(output, result.data(), result.size());
}
