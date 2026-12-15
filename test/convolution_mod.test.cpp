#define PROBLEM "https://judge.yosupo.jp/problem/convolution_mod_1000000007"
#include "../convolution/convolution_mod.hpp"
#include "../components/fast_io_residue_input.hpp"
#include "../components/fast_io_residues.hpp"
#include <cstddef>
#include <cstdint>
#include <vector>

int main() {
	fast_io_detail::ResidueInput input;
	FastOutput output;
	int n = 0, m = 0;
	input.read(n);
	input.read(m);
#if CP_GCC_LINUX64
	if (convolution_mod_detail::MixedBackend::Dense::fits(n, m)) {
		convolution_mod_detail::MixedBackend::Dense plan(n, m);
		read_unsigned(input, {n >= m ? plan.large() : plan.small(), std::size_t(n)});
		read_unsigned(input, {n >= m ? plan.small() : plan.large(), std::size_t(m)});
		fast_io_detail::write_residues(output, {plan.multiply(), std::size_t(n + m - 1)});
		return 0;
	}
#endif
	std::vector<std::uint32_t> a(n), b(m);
	read_unsigned(input, a);
	read_unsigned(input, b);
	fast_io_detail::write_residues(output, convolution_mod(a, b, 1000000007));
}
