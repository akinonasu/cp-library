#ifndef CP_FPS_SET_POWER_SERIES_HPP
#define CP_FPS_SET_POWER_SERIES_HPP

#include "../convolution/subset_convolution.hpp"
#include <algorithm>
#include <bit>
#include "../components/assert.hpp"
#include <cstddef>
#include <utility>
#include <vector>

template <class T>
std::vector<T> sps_exp(const std::vector<T> &s) {
	assert(std::has_single_bit(s.size()) && s[0] == T(0));
	std::vector<T> result{T(1)};
	result.reserve(s.size());
	for (std::size_t m = 1; m < s.size(); m *= 2) {
		const std::vector<T> block(s.begin() + m, s.begin() + 2 * m);
		auto high = subset_convolution(result, block);
		result.insert(result.end(), high.begin(), high.end());
	}
	return result;
}

template <class T>
std::vector<T> sps_log(const std::vector<T> &s) {
	assert(std::has_single_bit(s.size()) && s[0] == T(1));
	std::vector<T> result{T(0)}, inverse{T(1)};
	result.reserve(s.size());
	inverse.reserve(s.size() / 2);
	for (std::size_t m = 1; m < s.size(); m *= 2) {
		const std::vector<T> block(s.begin() + m, s.begin() + 2 * m);
		auto high = subset_convolution(inverse, block);
		result.insert(result.end(), high.begin(), high.end());
		if (2 * m < s.size()) {
			auto product = subset_convolution(inverse, high);
			for (const auto &x : product) inverse.push_back(T(0) - x);
		}
	}
	return result;
}

template <class T>
std::vector<T> sps_compose(const std::vector<T> &f, const std::vector<T> &s) {
	assert(std::has_single_bit(s.size()));
	if (f.empty()) return std::vector<T>(s.size(), T(0));
	const int n = std::countr_zero(s.size());
	const int d = std::min<std::size_t>(n, f.size() - 1);
	std::vector<T> coeff(d + 1, T(0));
	if (s[0] == T(0)) std::copy_n(f.begin(), d + 1, coeff.begin());
	else for (auto it = f.rbegin(); it != f.rend(); ++it) {
		for (int j = d; j > 0; --j) coeff[j] = coeff[j] * s[0] + coeff[j - 1];
		coeff[0] = coeff[0] * s[0] + *it;
	}
	if (!d) {
		std::vector<T> result(s.size(), T(0));
		result[0] = coeff[0];
		return result;
	}
	T fact(1);
	for (int j = 1; j <= d; ++j) {
		fact = fact * T(j);
		coeff[j] = coeff[j] * fact;
	}
	std::vector<std::vector<T>> derivative(d);
	for (int j = 0; j < d; ++j) {
		derivative[j].reserve(s.size() >> j);
		derivative[j].push_back(coeff[j]);
	}
	for (int bit = 0; bit < n; ++bit) {
		const std::size_t m = std::size_t(1) << bit;
		const std::vector<T> block(s.begin() + m, s.begin() + 2 * m);
		for (int j = 0; j < std::min(d, n - bit); ++j) {
			auto &row = derivative[j];
			if (j + 1 == d) {
				for (const auto &x : block) row.push_back(coeff[d] * x);
			} else {
				auto high = subset_convolution(derivative[j + 1], block);
				row.insert(row.end(), high.begin(), high.end());
			}
		}
	}
	return std::move(derivative[0]);
}

template <class T>
std::vector<T> sps_power_projection(const std::vector<T> &s, const std::vector<T> &w, int deg = -1) {
	assert(std::has_single_bit(s.size()) && w.size() == s.size() && deg >= -1);
	const std::size_t count = deg < 0 ? w.size() : std::size_t(deg);
	if (!count) return {};
	if (count == 1) return {w[0]};
	const int n = std::countr_zero(s.size());
	const int d = std::min<std::size_t>(n, count - 1);
	std::vector<T> coeff(d + 1, T(0));
	coeff[0] = w[0];
	std::vector<std::vector<T>> weight(d);
	for (int bit = n - 1; bit >= 0; --bit) {
		const std::size_t m = std::size_t(1) << bit;
		const std::vector<T> block(s.begin() + m, s.begin() + 2 * m);
		for (int j = std::min(d, n - bit); j > 0; --j) {
			const auto &prev = j == 1 ? w : weight[j - 1];
			if (j == d) {
				for (std::size_t k = 0; k < m; ++k) coeff[d] += prev[m + k] * block[k];
			} else {
				const std::vector<T> tail(prev.rend() - 2 * m, prev.rend() - m);
				auto high = subset_convolution(tail, block);
				auto &row = weight[j];
				row.resize(m, T(0));
				for (std::size_t k = 0; k < m; ++k) row[k] += high[m - 1 - k];
			}
		}
	}
	T fact(1);
	for (int j = 1; j <= d; ++j) {
		fact = fact * T(j);
		coeff[j] = (j == d ? coeff[d] : weight[j][0]) * fact;
	}
	if (s[0] == T(0)) {
		coeff.resize(count, T(0));
		return coeff;
	}
	std::vector<T> result;
	result.reserve(count);
	for (std::size_t i = 0; i < count; ++i) {
		result.push_back(coeff[0]);
		if (i + 1 == count) break;
		for (int j = 0; j < d; ++j) coeff[j] = coeff[j] * s[0] + coeff[j + 1];
		coeff[d] = coeff[d] * s[0];
	}
	return result;
}

#endif
