#define PROBLEM "https://judge.yosupo.jp/problem/bitwise_xor_convolution"
#include "../convolution/bitwise_convolution.hpp"
#include "../components/fast_io_residue_input.hpp"
#include "../components/fast_io_residues.hpp"
#include "../components/fps_workspace.hpp"
#include <cstddef>
#include <cstdio>
#include <utility>
#include <vector>

int main() {
#if CP_GCC_LINUX64
	fast_io_detail::ResidueInput input(stdin, 1u << 25);
#else
	fast_io_detail::ResidueInput input;
#endif
	int exponent = 0;
	input.read(exponent);
	const std::size_t n = std::size_t(1) << exponent;
	auto work = fps_detail::allocate_fps_words(2 * n);
	auto *a = work.get(), *b = a + n;
	read_unsigned(input, {a, 2 * n});
	FastOutput output;
#if CP_GCC_LINUX64 && !defined(BITWISE_CONVOLUTION_DISABLE_AVX2)
	using Kernel = bitwise_convolution_detail::Modular;
	if (n >= 256 && Kernel::vectorized()) {
		input.discard_read_pages();
		Kernel::xor_multiply(a, b, n);
		constexpr std::size_t block = 16384;
		if (n >= 4 * block) {
			std::setvbuf(stdout, nullptr, _IONBF, 0);
			char *text = reinterpret_cast<char *>(b);
			for (std::size_t i = 0; i < n; i += block) {
				fps_io_fields::detail::format(text, a + i, block, fps_io_fields::detail::kConstants);
				if (i + block == n) text[10 * block - 1] = '\n';
				fast_io_detail::BulkOutput::write(output, {text, 10 * block});
			}
			return 0;
		}
	} else
#endif
	{
		std::vector<mint> x(n), y(n);
		for (std::size_t i = 0; i < n; ++i) x[i] = mint::raw(a[i]), y[i] = mint::raw(b[i]);
		auto result = xor_convolution(std::move(x), std::move(y));
		for (std::size_t i = 0; i < n; ++i) a[i] = result[i].val();
	}
	fast_io_detail::write_residues(output, {a, n});
}
