#ifndef CP_COMPONENTS_FINITE_FIELD_POLYNOMIAL_HPP
#define CP_COMPONENTS_FINITE_FIELD_POLYNOMIAL_HPP

#include <bit>
#include "assert.hpp"
#include <cstdint>
#include <utility>
#include <vector>

namespace polynomial_detail {
template<class T>
struct FiniteFieldPolynomial {
	using P = std::vector<T>;

	static void trim(P &f) {
		while (!f.empty() && f.back() == T(0)) f.pop_back();
	}

	static void normalize(P &f) {
		trim(f);
		if (f.empty() || f.back() == T(1)) return;
		const T scale = f.back().inv();
		for (auto &x : f) x *= scale;
	}

	template<bool quotient = false>
	static P divide(P a, const P &f) {
		assert(!f.empty() && f.back() == T(1));
		if (a.size() < f.size()) {
			if constexpr (quotient) return {};
			trim(a);
			return a;
		}
		const std::size_t d = f.size() - 1;
		for (std::size_t i = a.size(); i-- > d;) {
			const T c = a[i];
			if (c == T(0)) continue;
			for (std::size_t j = 0; j < d; ++j) a[i - d + j] -= c * f[j];
		}
		if constexpr (quotient) a.erase(a.begin(), a.begin() + d);
		else a.resize(d);
		trim(a);
		return a;
	}

	static P gcd(P a, P b) {
		normalize(b);
		while (!b.empty()) {
			auto r = divide(std::move(a), b);
			normalize(r);
			a = std::move(b), b = std::move(r);
		}
		normalize(a);
		return a;
	}

	static P multiply_mod(const P &a, const P &b, const P &f) {
		if (a.empty() || b.empty()) return {};
		P c(a.size() + b.size() - 1);
		if (&a == &b) {
			for (std::size_t i = 0; i < a.size(); ++i) {
				c[2 * i] += a[i] * a[i];
				const T twice = a[i] + a[i];
				if (twice != T(0)) for (std::size_t j = 0; j < i; ++j) c[i + j] += twice * a[j];
			}
		} else {
			for (std::size_t i = 0; i < a.size(); ++i) if (a[i] != T(0))
				for (std::size_t j = 0; j < b.size(); ++j) c[i + j] += a[i] * b[j];
		}
		return divide(std::move(c), f);
	}

	static P power_mod(P a, std::uint32_t k, const P &f) {
		if (!k) return divide({T(1)}, f);
		a = divide(std::move(a), f);
		P result = a;
		for (auto bit = std::bit_floor(k) >> 1; bit; bit >>= 1) {
			result = multiply_mod(result, result, f);
			if (k & bit) result = multiply_mod(result, a, f);
		}
		return result;
	}
};
}

#endif
