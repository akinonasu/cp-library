#define PROBLEM "https://judge.yosupo.jp/problem/gcd_of_gaussian_integers"
#include "math/gaussian_integer.hpp"
#include "components/fast_io_bulk.hpp"

int main() {
	FastInput input;
	FastOutput output;
	int t = 0;
	input.read(t);
	std::vector<std::pair<GaussianInteger, GaussianInteger>> queries;
	queries.reserve(t);
	read_signed_records<4>(input, t, [&](int a, int b, int c, int d) {
		queries.emplace_back(GaussianInteger{a, b}, GaussianInteger{c, d});
	});
	const auto answer = gaussian_gcd(queries);
	write_unsigned_records<2>(output, t, [&](std::size_t i) {
		return std::array<std::uint32_t, 2>{std::uint32_t(answer[i].x), std::uint32_t(answer[i].y)};
	});
}
