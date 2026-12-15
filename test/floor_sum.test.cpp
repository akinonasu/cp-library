#define PROBLEM "https://judge.yosupo.jp/problem/sum_of_floor_of_linear"
#include "math/floor_sum.hpp"
#include "components/fast_io_bulk.hpp"

int main() {
	FastInput input;
	FastOutput output;
	int t = 0;
	input.read(t);
	read_unsigned_records<4>(input, t, [&](std::uint32_t n, std::uint32_t m, std::uint32_t a, std::uint32_t b) {
		output.println(floor_sum<std::uint64_t>(n, m, a, b));
	});
}
