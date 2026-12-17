#define PROBLEM "https://judge.yosupo.jp/problem/two_square_sum"
#include "math/two_square_sum.hpp"
#include "components/fast_io_output.hpp"

int main() {
	FastInput input;
	FastOutput output;
	int q = 0;
	input.read(q);
	while (q--) {
		std::uint64_t n = 0;
		input.read(n);
		const auto pairs = two_square_sum(n);
		output.println(pairs.size());
		write_unsigned_records<2>(output, pairs.size(), [&](std::size_t i) {
			auto [x, y] = pairs[i];
			return std::array<std::uint32_t, 2>{std::uint32_t(x), std::uint32_t(y)};
		});
	}
}
