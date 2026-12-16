#define PROBLEM "https://judge.yosupo.jp/problem/convolution_mod_2_64"
#include "../convolution/convolution_mod_2_64.hpp"
#include "../components/fast_io_u64.hpp"

int main() {
#if CP_GCC_LINUX64
	fast_io_detail::ResidueInput input(stdin, 1u << 25);
#else
	fast_io_detail::ResidueInput input;
#endif
	FastOutput output;
	fast_io_detail::U64Output writer(output);
	std::size_t n = 0, m = 0;
	input.read(n);
	input.read(m);
#if CP_GCC_LINUX64
	if (__builtin_cpu_supports("avx2") && ntt_u64_detail::Product::fits(n, m)) {
		ntt_u64_detail::Product product(n, m);
		fast_io_detail::read_u64(input, {n >= m ? product.large() : product.small(), n});
		fast_io_detail::read_u64(input, {n >= m ? product.small() : product.large(), m});
		auto left = n + m - 1;
		product.multiply([&](const std::uint64_t *values, std::size_t count) {
			left -= count;
			writer.write({values, count}, !left);
		});
		return 0;
	}
#endif
	std::vector<std::uint64_t> a(n), b(m);
	fast_io_detail::read_u64(input, a);
	fast_io_detail::read_u64(input, b);
	writer.write(convolution_mod_2_64(a, b));
}
