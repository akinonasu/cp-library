#ifndef CP_MATH_SUM_OF_EXPONENTIAL_TIMES_POLYNOMIAL_HPP
#define CP_MATH_SUM_OF_EXPONENTIAL_TIMES_POLYNOMIAL_HPP

#include "integer_power_table.hpp"
#include "../components/assert.hpp"
#include <utility>
#include <vector>

namespace exponential_sum_detail {
inline mint evaluate(std::vector<mint> values, mint r, long long n) {
	assert(values.size() < mint::mod());
	if (!n || values.empty()) return 0;
	if (r == 0) return values[0];
	const int m = int(values.size());
	mint weight = 1, sum = 0;
	for (int i = 0; i < m; ++i) {
		sum += values[i] * weight;
		if (i + 1 == n) return sum;
		values[i] = sum;
		weight *= r;
	}
	std::vector<mint> invfact(m + 1);
	mint fact = 1;
	for (int i = 2; i <= m; ++i) fact *= i;
	invfact[m] = fact.inv();
	for (int i = m; i > 0; --i) invfact[i - 1] = invfact[i] * i;

	mint constant = 0;
	if (r == 1) {
		values.emplace_back();
		for (int i = m; i > 0; --i) values[i] = values[i - 1];
		values[0] = 0;
	} else {
		mint t = 1;
		for (int i = m; i > 0; --i) {
			constant += t * invfact[i] * invfact[m - i] * values[i - 1];
			t *= -r;
		}
		constant *= fact / (1 - r).pow(m);
		if (n < 0) return constant;
		mint inverse = r.inv(), power = 1;
		for (auto &v : values) {
			v = (v - constant) * power;
			power *= inverse;
		}
		--n;
	}
	const int d = int(values.size()) - 1;
	const mint x = n;
	mint prefix = 1, suffix = 1;
	for (int i = 0; i <= d; ++i) {
		values[i] *= prefix * invfact[i] * invfact[d - i];
		prefix *= x - i;
	}
	mint result = 0;
	for (int i = d; i >= 0; --i) {
		result += suffix * values[i];
		suffix *= i - x;
	}
	return r == 1 ? result : constant + r.pow(n) * result;
}
}

[[nodiscard]] inline mint sum_of_exponential_times_polynomial(mint r, std::vector<mint> values, long long n) {
	assert(n >= 0);
	return exponential_sum_detail::evaluate(std::move(values), r, n);
}

[[nodiscard]] inline mint sum_of_exponential_times_polynomial(mint r, int k, long long n) {
	assert(k >= 0 && unsigned(k) < mint::mod() - 1 && n >= 0);
	if (!n) return 0;
	if (r == 0) return k == 0;
	return sum_of_exponential_times_polynomial(r, integer_power_table(k, k), n);
}

[[nodiscard]] inline mint sum_of_exponential_times_polynomial_limit(mint r, std::vector<mint> values) {
	assert(r != 1);
	return exponential_sum_detail::evaluate(std::move(values), r, -1);
}

[[nodiscard]] inline mint sum_of_exponential_times_polynomial_limit(mint r, int k) {
	assert(k >= 0 && unsigned(k) < mint::mod() - 1 && r != 1);
	if (r == 0) return k == 0;
	return sum_of_exponential_times_polynomial_limit(r, integer_power_table(k, k));
}

#endif
