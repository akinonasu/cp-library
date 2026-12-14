#ifndef CP_MATH_MATRIX_POWER_SUM_HPP
#define CP_MATH_MATRIX_POWER_SUM_HPP

#include "matrix.hpp"
#include <bit>
#include <cassert>
#include <cstdint>
#include <span>
#include <vector>

namespace matrix_detail {
template<class M>
struct SumBackend {};

template<class T>
struct SumBackend<Matrix<T, FastMatrixArithmetic<T>>> {
	using Power = FrobeniusPower<T>;
	static auto evaluate(const std::vector<std::uint32_t> &r, std::uint64_t k) {
		using Ops = ModularField<T>;
		std::vector<std::uint32_t> extended(r.size() + 1);
		extended[0] = Ops::neg(r[0]);
		for (std::size_t i = 1; i < r.size(); ++i) extended[i] = Ops::add(r[i - 1], Ops::neg(r[i]));
		extended.back() = Ops::add(r.back(), 1);
		auto p = Power::power(extended, k);
		for (std::size_t i = r.size(); i > 1; --i) p[i - 1] = Ops::add(p[i - 1], p[i]);
		p.erase(p.begin());
		return p;
	}
};
}

template<class M>
[[nodiscard]] M matrix_power_sum(const M &a, std::uint64_t k) {
	assert(a.rows() == a.cols());
	if (!k) return M(a.rows());
	using Backend = matrix_detail::SumBackend<M>;
	if constexpr (requires { typename Backend::Power; }) {
		using T = typename M::value_type;
		if constexpr (matrix_detail::small_modint<T>) if constexpr (matrix_detail::prime_modulus(T::mod())) {
			const int n = a.rows();
			if (n >= 16 && k >= (n < 64 ? 1024u : 64u)) {
				typename Backend::Power power(std::span(a.data(), std::size_t(n) * n), n);
				if (auto result = power.template run<Backend::evaluate>(k)) {
					M sum(n);
					std::copy(result->begin(), result->end(), sum.data());
					return sum;
				}
			}
		}
	}
	M sum = M::identity(a.rows());
	if (k == 1) return sum;
	sum += a;
	if (k == 2) return sum;
	M power = a * a;
	auto bit = std::bit_floor(k) >> 1;
	if (k & bit) {
		sum += power;
		if (bit == 1) return sum;
		power *= a;
	}
	for (bit >>= 1; bit > 1; bit >>= 1) {
		sum += power * sum;
		power *= power;
		if (k & bit) {
			sum += power;
			power *= a;
		}
	}
	if (k & 1) sum += power * (sum + power);
	else sum += power * sum;
	return sum;
}

#endif
