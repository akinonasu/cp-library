#ifndef CP_FPS_SHIFT_OF_SAMPLING_POINTS_HPP
#define CP_FPS_SHIFT_OF_SAMPLING_POINTS_HPP

#include "fps.hpp"
#include "../components/mint_factorials.hpp"
#include <algorithm>
#include <bit>
#include "../components/assert.hpp"
#include <type_traits>
#include <vector>

namespace fps_detail::sampling {
inline void shift(const fps &weights, int start, int count, mint *out) {
	using O = Operations<mint>;
	const int n = int(weights.size()), total = n + count - 1;
	fps sequence(total), reciprocal(total);
	mint cur = start - n + 1;
	for (auto &v : sequence) v = cur, ++cur;
	O::batch_inverse(reciprocal, sequence);
	mint product(1);
	for (int i = 0; i < n; ++i) product *= sequence[i];
	if (n <= 16 || count <= 16) {
		for (int i = 0; i < count; ++i) {
			mint value(0);
			for (int j = 0; j < n; ++j) value += weights[j] * reciprocal[n - 1 + i - j];
			out[i] = product * value;
			if (i + 1 < count) product *= sequence[n + i] * reciprocal[i];
		}
		return;
	}
	const int len = std::bit_ceil(unsigned(total));
#if CP_GCC_LINUX64
	if (len >= 64 && NTT::vectorized()) {
		using namespace multiply_detail;
		sequence = cyclic_prefix<Product>(weights, reciprocal, len, total, total);
	} else
#endif
	{
		sequence = weights;
		sequence.resize(len);
		fps kernel = reciprocal;
		kernel.resize(len);
		O::ntt(sequence);
		O::ntt(kernel);
		O::pointwise(sequence, sequence, kernel, len);
		O::ntt_inverse(sequence);
		product /= mint(len);
	}
	for (int i = 0; i < count; ++i) {
		out[i] = product * sequence[n - 1 + i];
		if (i + 1 < count) product *= mint(start + i + 1) * reciprocal[i];
	}
}
}

template <class T>
[[nodiscard]] FormalPowerSeries<T> shift_of_sampling_points(const std::vector<T> &values, std::type_identity_t<T> c, int m = -1) {
	using O = fps_detail::Operations<T>;
	assert(m >= -1 && values.size() <= (1u << 23));
	const int n = int(values.size());
	if (m == -1) m = n;
	if (!m) return {};
	assert(n > 0 && m <= (1 << 23) - n + 1);
	if constexpr (!std::is_same_v<T, mint>) {
		return O::export_work(shift_of_sampling_points(O::import_work(values), mint::raw(c.val()), m));
	} else {
		if (n == 1) return fps(m, values[0]);
		fps result(m), weights;
		int start = int(c.val());
		for (int i = 0; i < m;) {
			if (start < n) {
				const int count = std::min(n - start, m - i);
				std::copy_n(values.data() + start, count, result.data() + i);
				start += count;
				i += count;
				continue;
			}
			if (weights.empty()) {
				weights.resize(n);
				fps inverse(n);
				mint_detail::factorials(weights.data(), inverse.data(), n);
				for (int j = 0; j < n; ++j) {
					const auto v = values[j] * inverse[j] * inverse[n - 1 - j];
					weights[j] = (n - 1 - j) & 1 ? -v : v;
				}
			}
			const int count = std::min(int(mint::mod()) - start, m - i);
			fps_detail::sampling::shift(weights, start, count, result.data() + i);
			start = 0;
			i += count;
		}
		return result;
	}
}

#endif
