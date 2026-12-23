#ifndef CP_COMPONENTS_POLYNOMIAL_PRODUCT_TREE_HPP
#define CP_COMPONENTS_POLYNOMIAL_PRODUCT_TREE_HPP

#include "polynomial_multiply.hpp"
#include <algorithm>
#include "assert.hpp"
#include <cstddef>
#include <utility>
#include <vector>

namespace polynomial_detail {
template<class F, std::size_t Limit = 1U << 23>
struct ProductTree : Products<F, Limit> {
	using Products<F, Limit>::multiply;
	using Products<F, Limit>::multiply_low;
	static_assert(Limit >= 2);
	using T = typename F::value_type;
	std::size_t size = 1, count;
	std::vector<F> product;
	static void trim(F& f) { while (!f.empty() && f.back() == T(0)) f.pop_back(); }


	explicit ProductTree(const std::vector<T>& xs) : count(xs.size()) {
		assert(count <= Limit);
		while (size < count) size <<= 1;
		product.resize(2 * size);
		for (std::size_t i = 0; i < size; ++i)
			product[size + i] = i < count ? F{-xs[i], T(1)} : F{T(1)};
		for (std::size_t i = size; --i;) {
			const auto& a = product[2 * i];
			const auto& b = product[2 * i + 1];
			product[i] = b.size() == 1 ? a : multiply(a, b);
		}
	}

	std::vector<T> evaluate(const F& f) const {
		std::vector<T> result(count);
		if (!count) return result;
		auto visit = [&](auto&& self, std::size_t node, std::size_t first, std::size_t width, const F& value) -> void {
			if (value.empty()) return;
			if (width <= 32) {
				const auto last = std::min(count, first + width);
				for (std::size_t i = first; i < last; ++i) {
					T x = -product[size + i][0], y = value.back();
					for (std::size_t j = value.size() - 1; j; --j) y = y * x + value[j - 1];
					result[i] = y;
				}
				return;
			}
			if (value.size() >= product[node].size()) {
				F rem = value.divmod(product[node]).second;
				self(self, node, first, width, rem);
				return;
			}
			width /= 2;
			self(self, node * 2, first, width, value);
			if (first + width < count) self(self, node * 2 + 1, first + width, width, value);
		};
		visit(visit, 1, 0, size, f);
		return result;
	}

	F interpolate(const std::vector<T>& ys) const {
		assert(ys.size() == count);
		if (!count) return {};
		F derivative = product[1].diff();
		trim(derivative);
		std::vector<T> denominator = evaluate(derivative), prefix(count + 1, T(1));
		for (std::size_t i = 0; i < count; ++i) {
			assert(denominator[i] != T(0));
			prefix[i + 1] = prefix[i] * denominator[i];
		}
		T inverse = prefix[count].inv();
		for (std::size_t i = count; i--;) {
			prefix[i] *= ys[i] * inverse;
			inverse *= denominator[i];
		}
		auto combine = [&](auto&& self, std::size_t node, std::size_t first, std::size_t width) -> F {
			if (width <= 16) {
				const auto& p = product[node];
				const auto length = p.size() - 1;
				F result(length, T(0));
				for (std::size_t i = first; i < first + length; ++i) {
					T x = -product[size + i][0], quotient = T(1);
					for (std::size_t j = length; j; --j) {
						result[j - 1] += prefix[i] * quotient;
						quotient = quotient * x + p[j - 1];
					}
				}
				return result;
			}
			width /= 2;
			F left = self(self, node * 2, first, width);
			if (first + width >= count) return left;
			F right = self(self, node * 2 + 1, first + width, width);
			return F::multiply(left, product[node * 2 + 1]) + F::multiply(right, product[node * 2]);
		};
		F result = combine(combine, 1, 0, size);
		result.resize(count);
		return result;
	}
};
}

#endif
