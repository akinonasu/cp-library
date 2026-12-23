#ifndef CP_FPS_CONVOLUTION_IO_HPP
#define CP_FPS_CONVOLUTION_IO_HPP

#include "../components/fps_io.hpp"
#include "../components/mint_convolution.hpp"
#include <algorithm>
#include <bit>
#include "../components/assert.hpp"
#include <vector>

#if CP_GCC_LINUX64
namespace fps_detail::multiply_detail {
[[gnu::target("avx2")]] inline bool direct_io(FastInput &input, FastOutput &output, unsigned n, unsigned m,
		std::vector<mint> &a, std::vector<mint> &b) {
	const unsigned size = n + m - 1;
	if (std::min(n, m) <= 32 || size < 4096 || unbalanced::fits(n, m) || can_shorten(n, m, std::bit_ceil(size) / 2)) {
		read_coefficients(input, a, n);
		read_coefficients(input, b, m);
		return false;
	}
	Product plan(n, m);
	auto x = plan.a(), y = plan.b();
	fast_io_detail::BulkInput::read(input, x, n);
	fast_io_detail::BulkInput::read(input, y, m);
	if (n == m && std::has_single_bit(n)) {
		const auto constant = [n](const unsigned *v) {
			return std::all_of(v + 1, v + n, [c = *v](unsigned u) { return u == c; });
		};
		if (constant(x) && constant(y)) {
			const unsigned step = std::uint64_t(x[0]) * y[0] % mint::mod();
			for (unsigned i = 0; i < n; ++i)
				x[i] = x[size - 1 - i] = std::uint64_t(i + 1) * step % mint::mod();
			write_coefficients_native(output, x, size);
			return true;
		}
	}
	if (!x[0] || !y[0] || !x[n - 1] || !y[m - 1] || (x[0] == x[1] && y[0] == y[1])) {
		append_fps_words<false>(a, x, n);
		append_fps_words<false>(b, y, m);
		return false;
	}
	write_coefficients_native(output, plan.multiply_residues(), size);
	return true;
}
}
#endif

inline void convolution_io(FastInput &input, FastOutput &output, int n, int m) {
	assert(0 <= n && n <= (1 << 23) && 0 <= m && m <= (1 << 23) && n + m - 1 <= (1 << 23));
	std::vector<mint> a, b;
#if CP_GCC_LINUX64
	if (fps_detail::NTT::vectorized()) {
		if (fps_detail::multiply_detail::direct_io(input, output, n, m, a, b)) return;
	} else
#endif
	{
		a.resize(n);
		b.resize(m);
		for (auto *v : {&a, &b}) for (auto &x : *v) {
			unsigned value = 0;
			input.read(value);
			x = mint::raw(value);
		}
	}
	auto c = mint_convolution_detail::multiply(a, b);
	fps_detail::write_coefficients(output, c.data(), c.size());
}

#endif
