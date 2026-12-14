#define PROBLEM "https://judge.yosupo.jp/problem/zalgorithm"
#include "string/z_algorithm.hpp"
#include "components/fast_io_output_values.hpp"

int main() {
	FastInput input;
	FastOutput output;
	const auto z = z_algorithm(input.token());
	write_unsigned_values<unsigned>(output, z.size(), [&](std::size_t i) { return z[i]; });
}
