#ifndef CP_FPS_INTERPOLATE_GEOMETRIC_HPP
#define CP_FPS_INTERPOLATE_GEOMETRIC_HPP

#include "fps.hpp"
#include <bit>

#if CP_GCC_X86
#pragma GCC push_options
#pragma GCC optimize("O3")
#endif

template<class T>
FormalPowerSeries<T> interpolate_geometric(const std::vector<T> &ys, std::type_identity_t<T> a,
		std::type_identity_t<T> r) {
	using O = fps_detail::Operations<T>;
	if (ys.size() <= 1) return ys;
	assert(a != T(0) && ys.size() <= (1u << 22));
	if (r == T(0)) {
		assert(ys.size() == 2);
		return {ys[1], (ys[0] - ys[1]) / a};
	}
	if constexpr (!std::is_same_v<T, mint>) {
		return O::export_work(interpolate_geometric(O::import_work(ys), mint::raw(a.val()), mint::raw(r.val())));
	} else {
		const int n = int(ys.size()), size = std::bit_ceil(unsigned(2 * n - 1));
		fps factorial(n), inverse(n), kernel(size), values(size);
		T power = 1, weight = 1, product = 1;
		for (int i = 0; i < n; ++i) {
			factorial[i] = product;
			kernel[i] = weight;
			weight *= -power, power *= r;
			product *= 1 - power;
		}
		O::batch_inverse(inverse, factorial);
		for (int i = 0; i < n; ++i) {
			kernel[i] *= inverse[i];
			values[i] = ys[i] * inverse[i];
		}
		O::ntt_half(kernel);
		auto convolve = [&] {
			O::ntt_half(values);
			O::pointwise(values, values, kernel, size);
			O::ntt_inverse(values);
		};
		convolve();
		const T ratio = r.inv();
		power = 1, weight = T(size).inv();
		weight *= weight;
		for (int i = 0; i < n; ++i) {
			values[i] *= weight * factorial[i];
			weight *= -power, power *= ratio;
		}
		std::reverse(values.begin(), values.begin() + n);
		std::fill(values.begin() + n, values.begin() + size / 2, T(0));
		convolve();
		std::reverse(values.begin(), values.begin() + n);
		values.resize(n);
		O::pointwise(values, values, inverse, n);
		O::geometric_scale(values, T(1), a.inv());
		return values;
	}
}

#if CP_GCC_X86
#pragma GCC pop_options
#endif

#endif
