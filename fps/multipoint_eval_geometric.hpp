#ifndef CP_FPS_MULTIPOINT_EVAL_GEOMETRIC_HPP
#define CP_FPS_MULTIPOINT_EVAL_GEOMETRIC_HPP

#include "fps.hpp"
#include <bit>

#if CP_GCC_X86
#pragma GCC push_options
#pragma GCC optimize("O3")
#endif

template<class T>
std::vector<T> multipoint_eval_geometric(const FormalPowerSeries<T> &f, std::type_identity_t<T> a,
		std::type_identity_t<T> r, int m) {
	using O = fps_detail::Operations<T>;
	assert(m >= 0);
	if (!m) return {};
	if (f.empty()) return std::vector<T>(m);
	if (a == T(0) || f.size() == 1) return std::vector<T>(m, f[0]);
	if (r == T(1) || m == 1) return std::vector<T>(m, f.eval(a));
	if (r == T(0)) {
		std::vector<T> values(m, f[0]);
		values[0] = f.eval(a);
		return values;
	}
	assert(f.size() + m - 1 <= (1u << 23));
	if constexpr (!std::is_same_v<T, mint>) {
		return O::export_work(multipoint_eval_geometric(O::import_work(f), mint::raw(a.val()), mint::raw(r.val()), m));
	} else {
		const int n = int(f.size());
		if (n <= 16 || m <= 8) {
			std::vector<T> values(m);
			for (T &x : values) x = f.eval(a), a *= r;
			return values;
		}
		const int size = std::bit_ceil(unsigned(n + m - 1));
		std::vector<T> x(size), kernel(size);
		const T inverse = r.inv();
		T scale = 1, power = 1, step = 1;
		for (int i = 0; i < n; ++i) {
			x[n - 1 - i] = f[i] * scale;
			scale *= a, a *= inverse;
		}
		for (int i = 0; i < n + m - 1; ++i) {
			kernel[i] = power;
			power *= step, step *= r;
		}
		if (2 * n <= size) O::ntt_half(x);
		else O::ntt(x);
		O::ntt(kernel);
		O::pointwise(x, x, kernel, size);
		O::ntt_inverse(x);
		scale = T(size).inv(), step = 1;
		for (int i = 0; i < m; ++i) {
			x[i] = x[n - 1 + i] * scale;
			scale *= step, step *= inverse;
		}
		x.resize(m);
		return x;
	}
}

#if CP_GCC_X86
#pragma GCC pop_options
#endif

#endif
