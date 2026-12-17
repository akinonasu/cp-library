#define PROBLEM "https://judge.yosupo.jp/problem/power_projection_of_set_power_series"
#include "fps/set_power_series.hpp"
#include "test/fixtures/mint_io.hpp"
#include "components/fps_write.hpp"
#include <vector>

int main() {
	FastInput input;
	FastOutput output;
	int n = 0, m = 0;
	input.read(n);
	input.read(m);
	std::vector<mint> s(1 << n), w(1 << n);
	read_mints(input, s);
	read_mints(input, w);
	const auto result = sps_power_projection(s, w, m);
	fps_detail::write_coefficients(output, result.data(), result.size());
}
