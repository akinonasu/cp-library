#ifndef CP_FPS_POLYNOMIAL_FACTORIZATION_HPP
#define CP_FPS_POLYNOMIAL_FACTORIZATION_HPP

#include "../components/finite_field_polynomial.hpp"
#include "../components/matrix_base_arithmetic.hpp"
#include "../components/splitmix64.hpp"
#include <algorithm>
#include <chrono>
#include <limits>

namespace polynomial_detail {
template<class T>
std::vector<std::vector<T>> berlekamp(const std::vector<T> &f) {
	using A = FiniteFieldPolynomial<T>;
	using P = std::vector<T>;
	const int n = int(f.size()) - 1;
	const std::uint32_t p = T::mod();
	P matrix(std::size_t(n) * n);
	const P frobenius = A::power_mod({0, 1}, p, f);
	P column{1};
	for (int j = 0; j < n; ++j) {
		for (std::size_t i = 0; i < column.size(); ++i) matrix[i * n + j] = column[i];
		matrix[std::size_t(j) * n + j] -= T(1);
		if (j + 1 < n) column = A::multiply_mod(column, frobenius, f);
	}
	using Field = matrix_detail::Field<T>;
	const auto pivots = matrix_detail::eliminate<Field>(matrix, n, n, n, true, 0).pivots;
	const auto count = n - pivots.size();
	std::vector<P> parts{f};
	SplitMix64 random(std::chrono::steady_clock::now().time_since_epoch().count());
	while (parts.size() < count) {
		P sample(n);
		for (auto &x : sample) x = T::raw(random() % p);
		for (int j : pivots) sample[j] = 0;
		for (std::size_t i = 0; i < pivots.size(); ++i)
			sample[pivots[i]] = -Field::dot(matrix.data() + i * n, sample.data(), n);
		const auto end = parts.size();
		for (std::size_t i = 0; i < end; ++i) {
			auto &g = parts[i];
			if (g.size() <= 2) continue;
			P h = A::divide(sample, g);
			if (p != 2) {
				h = A::power_mod(std::move(h), (p - 1) / 2, g);
				if (h.empty()) continue;
				h[0] -= T(1);
			}
			auto factor = A::gcd(g, std::move(h));
			if (factor.size() == 1 || factor.size() == g.size()) continue;
			g = A::template divide<true>(std::move(g), factor);
			parts.push_back(std::move(factor));
		}
	}
	return parts;
}
}

template<class T>
std::vector<std::pair<std::vector<T>, int>> polynomial_factorization(std::vector<T> f) {
	using A = polynomial_detail::FiniteFieldPolynomial<T>;
	using P = std::vector<T>;
	A::normalize(f);
	assert(!f.empty() && f.size() <= std::numeric_limits<int>::max());
	if (f.size() == 1) return {};
	std::vector<std::pair<P, int>> result;
	for (P &g : polynomial_detail::berlekamp(f)) {
		const int degree = int(g.size()) - 1;
		while (g.size() > 2) {
			P derivative(g.size() - 1);
			for (std::size_t i = 1; i < g.size(); ++i) derivative[i - 1] = T(i) * g[i];
			A::trim(derivative);
			if (!derivative.empty()) {
				auto repeated = A::gcd(g, std::move(derivative));
				if (repeated.size() > 1) g = A::template divide<true>(std::move(g), repeated);
				break;
			}
			const std::size_t d = (g.size() - 1) / T::mod();
			for (std::size_t i = 1; i <= d; ++i) g[i] = g[i * T::mod()];
			g.resize(d + 1);
		}
		const int multiplicity = degree / (int(g.size()) - 1);
		result.emplace_back(std::move(g), multiplicity);
	}
	std::sort(result.begin(), result.end(), [](const auto &a, const auto &b) {
		if (a.first.size() != b.first.size()) return a.first.size() < b.first.size();
		return std::lexicographical_compare(a.first.begin(), a.first.end(), b.first.begin(), b.first.end(),
			[](T x, T y) { return x.val() < y.val(); });
	});
	return result;
}

#endif
