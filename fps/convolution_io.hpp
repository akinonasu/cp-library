#ifndef CP_FPS_CONVOLUTION_IO_HPP
#define CP_FPS_CONVOLUTION_IO_HPP

#include "../components/fps_io.hpp"
#include "../components/mint_convolution.hpp"
#include <cassert>
#include <vector>

inline void convolution_io(FastInput &input, FastOutput &output, int n, int m) {
	assert(0 <= n && n <= (1 << 23) && 0 <= m && m <= (1 << 23) && n + m - 1 <= (1 << 23));
	std::vector<mint> a, b;
#if CP_GCC_LINUX64
	if (fps_detail::NTT::vectorized()) {
		fps_detail::read_coefficients(input, a, n);
		fps_detail::read_coefficients(input, b, m);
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
