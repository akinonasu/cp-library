#ifndef CYCLIC_CONVOLUTION_LIGHT_HPP
#define CYCLIC_CONVOLUTION_LIGHT_HPP

#include <algorithm>
#include "../components/assert.hpp"
#include <cstddef>
#include <vector>

#include "convolution_light.hpp"

namespace light_convolution {
template <bool negative = false, class T>
std::vector<T> cyclic_convolution(const std::vector<T> &a, const std::vector<T> &b, std::size_t n) {
	assert(n > 0);
	auto fold = [n](const std::vector<T> &v) {
		std::vector<T> result(n, T(0));
		bool minus = false;
		for (std::size_t i = 0; i < v.size(); minus = !minus) {
			const auto count = std::min(n, v.size() - i);
			for (std::size_t j = 0; j < count; ++j, ++i) {
				if constexpr (negative) {
					if (minus) result[j] -= v[i];
					else result[j] += v[i];
				} else result[j] += v[i];
			}
		}
		return result;
	};
	auto x = fold(a);
	auto product = &a == &b ? light_convolution::convolution(x, x) : light_convolution::convolution(x, fold(b));
	std::copy_n(product.begin(), n, x.begin());
	for (std::size_t i = n; i < product.size(); ++i) {
		if constexpr (negative) x[i - n] -= product[i];
		else x[i - n] += product[i];
	}
	return x;
}

}

#ifndef CP_CYCLIC_CONVOLUTION_API
#define CP_CYCLIC_CONVOLUTION_API 1
using light_convolution::cyclic_convolution;
#endif

#endif
