#define PROBLEM "https://judge.yosupo.jp/problem/dirichlet_convolution_and_prefix_sums"
#define TIME_LIMIT 30
#include "math/dirichlet_prefix_sums.hpp"
#include "test/fixtures/mint_io.hpp"
#include "components/fast_io_output_values.hpp"

int main() {
	FastInput input;
	FastOutput output;
	int t = 0;
	input.read(t);
	while (t--) {
		std::uint64_t n = 0;
		input.read(n);
		DirichletPrefixSums<mint> sums(n);
		std::vector<mint> f(sums.size()), g(sums.size());
		read_mints(input, f);
		read_mints(input, g);
		const auto h = sums.convolution(f, g);
		write_unsigned_values<unsigned>(output, h.size(), [&](std::size_t i) { return h[i].val(); });
	}
}
