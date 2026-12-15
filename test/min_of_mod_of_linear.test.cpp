#define PROBLEM "https://judge.yosupo.jp/problem/min_of_mod_of_linear"
#include "math/min_of_mod_of_linear.hpp"
#include "components/fast_io_bulk.hpp"
#include <cstdint>

int main() {
	FastInput input;
	FastOutput output;
	int t = 0;
	input.read(t);
	read_unsigned_records<4>(input, t, [&](std::uint32_t n, std::uint32_t m, std::uint32_t a, std::uint32_t b) {
		output.println(std::uint32_t(min_of_mod_of_linear(n, m, a, b)));
	});
}
